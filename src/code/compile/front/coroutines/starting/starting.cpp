#include "code/compile/front/coroutines/starting/starting.h"
#include "code/compile/front/coroutines/finding/finding.h"
#include "code/compile/front/coroutines/running/running.h"
#include "code/compile/front/coroutines/waiting/waiting.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/exceptions/pads/pads.h"
#include "code/compile/front/exceptions/support/support.h"
#include "code/compile/front/exceptions/tries/tries.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/mangle/mangle.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/passing/passing.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statements/bindings/bindings.h"
#include "code/compile/front/statements/blocks/blocks.h"
#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/statements/jumps/jumps.h"
#include "code/compile/front/types/types.h"

int32_t code::starting_promise ( translation& t, int32_t place ) {

	const emission& here = t.emissions [ t.emit ];
	const type_entry shape = types_at ( t.types, t.functions [ here.function ].type );
	stock::list < template_argument > given;

	given.emplace ( ).type = here.result_type;

	if ( calls_is_member ( t, here.function ) ) {

		int32_t object = types_at ( t.types, here.this_type ).base;

		given.emplace ( ).type = t.functions [ here.function ].flags & FUNCTION_ON_TEMPORARY ? types_rvalue ( t.types, object ) : types_reference ( t.types, object );

	}

	for ( int32_t i = 0; i < shape.count; i++ )
		given.emplace ( ).type = t.types.lists [ shape.first + i ];

	int32_t traits = statements_std_class ( t, "coroutine_traits", given.data ( ), given.count ( ), place );
	int32_t found = traits < 0 ? -1 : scopes_find_here ( t, t.records [ traits ].members, names_intern ( t.names, "promise_type" ) );
	int32_t promise = found >= 0 && t.symbols [ found ].kind == symbol_kind::TYPE ? types_unqualified ( t.types, t.symbols [ found ].type ) : 0;

	if ( types_is_record ( t.types, promise ) )
		return scopes_complete ( t, promise, place ) ? promise : 0;

	stock::writer message;

	if ( traits < 0 ) {

		message.add ( "a function that suspends needs std::coroutine_traits; include <coroutine>" );

	} else {

		message.add ( "a function that suspends cannot return " );
		scopes_write_type ( t, t.emissions [ t.emit ].result_type, message );
		message.add ( ": it has no promise_type" );

	}

	read_problem ( t, place, message );

	return 0;

}

bool code::starting_possible ( translation& t, int32_t place ) {

	const emission& here = t.emissions [ t.emit ];
	function& one = t.functions [ here.function ];
	const char* why = nullptr;

	if ( one.record >= 0 && t.records [ one.record ].is_lambda )
		one.flags &= ~FUNCTION_CONSTEXPR;

	if ( one.flags & ( FUNCTION_CONSTRUCTOR | FUNCTION_DESTRUCTOR ) )
		why = "a constructor or destructor cannot suspend";
	else if ( mangle_starts_program ( t, here.function ) )
		why = "main cannot suspend";
	else if ( one.flags & ( FUNCTION_CONSTEXPR | FUNCTION_CONSTEVAL ) )
		why = "a constexpr function cannot suspend";
	else if ( types_at ( t.types, one.type ).variadic )
		why = "a function with ... parameters cannot suspend";
	else if ( one.flags & FUNCTION_TRY )
		why = "a function that suspends has its try block inside its body";
	else if ( here.deduce_result )
		why = "a function that suspends needs its result type written out";

	if ( why )
		read_problem ( t, place, why );

	return why == nullptr;

}

void code::starting_plan_frame ( translation& t, starting_plan& plan ) {

	const coroutine_state& here = t.emissions [ t.emit ].coroutine;

	plan.frame.size = SUSPEND_ORIGIN;
	suspend_place ( plan.frame, scopes_size ( t, here.promise_type ), scopes_align ( t, here.promise_type ) );
	plan.index = suspend_place ( plan.frame, 4, 4 );

	if ( t.emissions [ t.emit ].this_value >= 0 )
		plan.object = suspend_place ( plan.frame, 8, 8 );

	for ( int32_t index : here.parameters ) {

		int32_t type = t.variables [ index ].type;
		bool reference = t.variables [ index ].reference;

		plan.parameters.push ( suspend_place ( plan.frame, reference ? 8 : stock::max < int64_t > ( scopes_size ( t, type ), 1 ), reference ? 8 : scopes_align ( t, type ) ) );

	}

}

void code::starting_body_symbol ( translation& t, starting_plan& plan ) {

	const ir_symbol started = t.module.symbols [ lower_function ( t )->symbol ];
	stock::writer name;

	name.add ( started.name ).add ( ".body" );
	plan.body = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::FUNCTION );

	ir_symbol& made = t.module.symbols [ plan.body ];

	made.shown = started.shown;
	made.section = started.section;
	made.defined = true;
	made.local = started.local;
	made.shared = started.shared;
	made.firm = true;
	made.file = started.file;
	made.line = started.line;

}

void code::starting_hold ( translation& t, int32_t raw, int32_t size, bool only_thrown ) {

	emission& here = t.emissions [ t.emit ];
	memory_release release;
	cleanup_entry held;

	release.record = types_at ( t.types, here.coroutine.promise_type ).entity;
	release.pointer = raw;
	release.size = size;
	held.kind = cleanup_kind::MEMORY;
	held.extra = here.releases.count ( );
	held.only_thrown = only_thrown;
	here.releases.push ( release );
	here.cleanups.push ( held );

}

int32_t code::starting_allocate ( translation& t, starting_plan& plan, int32_t place ) {

	int32_t record = types_at ( t.types, t.emissions [ t.emit ].coroutine.promise_type ).entity;
	int32_t name = dynamic_name ( t, true, false );
	int32_t nothrow = waiting_has ( t, "get_return_object_on_allocation_failure" ) ? scopes_find_here ( t, t.std_scope, names_intern ( t.names, "nothrow" ) ) : -1;
	int32_t chosen = -1;
	int32_t raw = -1;
	stock::list < operand > placement;

	plan.total = lower_constant ( t, ir_type::I64, 0 );

	if ( scopes_find_here ( t, t.records [ record ].members, name ) >= 0 ) {

		int32_t failures = t.quiet_failures;

		placement = plan.given;
		t.quiet++;
		raw = dynamic_allocate ( t, dynamic_lookup ( t, record, name, false ), plan.total, SUSPEND_ORIGIN, placement, chosen, place );
		t.quiet--;
		t.quiet_failures = failures;
		placement.clear ( );

	} else if ( nothrow >= 0 ) {

		placement.push ( expressions_variable ( t, t.symbols [ nothrow ].entity, place ) );

	}

	if ( chosen < 0 )
		raw = dynamic_allocate ( t, dynamic_lookup ( t, record, name, false ), plan.total, SUSPEND_ORIGIN, placement, chosen, place );

	return raw;

}

void code::starting_failed ( translation& t, int32_t raw, int32_t place ) {

	if ( !waiting_has ( t, "get_return_object_on_allocation_failure" ) )
		return;

	int32_t failed = lower_block ( t );
	int32_t made = lower_block ( t );
	int32_t mark = cleanup_mark ( t );
	stock::list < operand > none;

	lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, raw, lower_constant ( t, ir_type::I64, 0 ) ), made, failed );
	lower_enter ( t, failed );
	statements_return_value ( t, calls_object ( t, calls_self ( -1, t.emissions [ t.emit ].coroutine.promise_type, true, place ), "get_return_object_on_allocation_failure", none, place ), -1, mark, place );
	lower_enter ( t, made );

}

void code::starting_parameters ( translation& t, const starting_plan& plan, int32_t place ) {

	const coroutine_state here = t.emissions [ t.emit ].coroutine;

	if ( plan.object >= 0 )
		lower_store ( t, lower_offset ( t, here.frame, plan.object ), t.emissions [ t.emit ].this_value );

	for ( int32_t i = 0; i < plan.parameters.count ( ); i++ ) {

		const variable one = t.variables [ here.parameters [ i ] ];
		init_place at;

		at.address = lower_offset ( t, here.frame, plan.parameters [ i ] );

		if ( one.reference || !types_is_record ( t.types, one.type ) ) {

			lower_copy ( t, at.address, one.address, one.reference ? 8 : scopes_copy_size ( t, one.type ) );
			continue;

		}

		initialize_from ( t, at, types_unqualified ( t.types, one.type ), calls_self ( one.address, one.type, false, place ), place );
		cleanup_hold ( t, at.address, one.type, false, -1 );

	}

}

void code::starting_build_promise ( translation& t, const starting_plan& plan, int32_t place ) {

	int32_t type = t.emissions [ t.emit ].coroutine.promise_type;
	stock::list < operand > given = plan.given;
	operand callee;
	init_place at;

	at.address = lower_offset ( t, t.emissions [ t.emit ].coroutine.frame, RUNNING_FRAME_PROMISE );
	callee.kind = operand_kind::OVERLOADS;
	callee.symbol = initialize_constructors ( t, type );
	callee.object = at.address;
	callee.object_type = type;
	callee.type = types_builtin ( type_kind::VOID );

	for ( int32_t i = 0; i < plan.parameters.count ( ); i++ ) {

		const variable& one = t.variables [ t.emissions [ t.emit ].coroutine.parameters [ i ] ];
		int32_t address = lower_offset ( t, t.emissions [ t.emit ].coroutine.frame, plan.parameters [ i ] );

		if ( !one.reference )
			given [ given.count ( ) - plan.parameters.count ( ) + i ].value = address;

	}

	int32_t chosen = -1;

	if ( callee.symbol >= 0 && !given.empty ( ) ) {

		int32_t failures = t.quiet_failures;

		t.quiet++;
		chosen = calls_resolve ( t, callee, given, place );
		t.quiet--;
		t.quiet_failures = failures;

	}

	if ( chosen >= 0 )
		calls_function ( t, chosen, at.address, type, given, place );
	else
		initialize_default ( t, at, type, place );

	cleanup_hold ( t, at.address, type, false, -1 );

}

void code::starting_return ( translation& t, int32_t depth, int32_t place ) {

	const coroutine_state here = t.emissions [ t.emit ].coroutine;
	int32_t result = t.emissions [ t.emit ].result_type;
	int32_t mark = cleanup_mark ( t );
	stock::list < operand > none;
	operand made = calls_object ( t, waiting_promise ( t ), "get_return_object", none, place );
	bool direct = types_is_record ( t.types, result ) && convert_same_unqualified ( t, made.type, result );
	init_place at;

	if ( direct ) {

		at.address = t.emissions [ t.emit ].memory_result ? t.emissions [ t.emit ].sret : lower_slot ( t, passing_result_room ( passing_shape ( t, result ) ), scopes_align ( t, result ) );
		initialize_from ( t, at, types_unqualified ( t.types, result ), made, place );

	}

	cleanup_let_go ( t, depth );

	if ( direct )
		cleanup_hold ( t, at.address, result, false, -1 );

	int32_t called = lower_call ( t, ir_type::NONE, -1, running_resume ( t ), &here.frame, 1 );

	pads_guard ( t, called );
	cleanup_let_go ( t, depth );

	if ( direct )
		statements_leave ( t, t.emissions [ t.emit ].memory_result ? at.address : passing_returned ( t, result, at.address ), mark, -1, place );
	else if ( types_kind ( t.types, result ) == type_kind::VOID )
		statements_leave ( t, -1, mark, -1, place );
	else if ( !expressions_is_bad ( made ) )
		statements_return_value ( t, made, -1, mark, place );

}

void code::starting_enter ( translation& t, starting_plan& plan, int32_t place ) {

	emission& here = t.emissions [ t.emit ];

	here.coroutine.frame = passing_take ( t, passed_shape ( ), true );
	here.coroutine.destroying = passing_take ( t, passing_flag ( ), true );
	here.coroutine.index = lower_offset ( t, here.coroutine.frame, plan.index );

	if ( plan.object >= 0 )
		here.this_value = lower_load ( t, ir_type::I64, lower_offset ( t, here.coroutine.frame, plan.object ) );

	plan.freed = lower_constant ( t, ir_type::I64, 0 );
	starting_hold ( t, lower_load ( t, ir_type::I64, lower_offset ( t, here.coroutine.frame, RUNNING_FRAME_RAW ) ), plan.freed, false );

	for ( int32_t i = 0; i < plan.parameters.count ( ); i++ ) {

		int32_t index = t.emissions [ t.emit ].coroutine.parameters [ i ];
		int32_t address = lower_offset ( t, t.emissions [ t.emit ].coroutine.frame, plan.parameters [ i ] );

		t.variables [ index ].address = address;
		lower_home ( t, t.variables [ index ].name, t.variables [ index ].type, address, place, true );

		if ( !t.variables [ index ].reference )
			cleanup_push ( t, address, t.variables [ index ].type );

	}

	cleanup_push ( t, lower_offset ( t, t.emissions [ t.emit ].coroutine.frame, RUNNING_FRAME_PROMISE ), t.emissions [ t.emit ].coroutine.promise_type );

}

void code::starting_given ( translation& t, starting_plan& plan, int32_t place ) {

	const emission& here = t.emissions [ t.emit ];

	if ( plan.object >= 0 )
		plan.given.push ( calls_self ( here.this_value, types_at ( t.types, here.this_type ).base, true, place ) );

	for ( int32_t index : t.emissions [ t.emit ].coroutine.parameters )
		plan.given.push ( expressions_variable ( t, index, place ) );

}

void code::starting_swap ( translation& t, const starting_plan& plan ) {

	emission& here = t.emissions [ t.emit ];
	int32_t start = t.module.functions [ here.ir ].start;

	here.ir = t.module.functions.count ( );
	here.passed = passing_state ( );
	here.passed.system = t.module.system;
	here.passed.processor = t.module.processor;
	here.shapes.clear ( );
	here.arrived.clear ( );
	here.sites.clear ( );
	here.cleanups.clear ( );
	here.temporaries.clear ( );
	here.releases.clear ( );
	here.steps.clear ( );
	here.ending = -1;
	here.leaving = -1;
	here.contains = false;
	here.memory_result = false;

	ir_function& made = t.module.functions.emplace ( );

	t.module.symbols [ plan.body ].function = here.ir;
	made.symbol = plan.body;
	made.start = start;
	made.place = start;
	made.result = ir_type::I64;
	made.entry = ir_block_add ( made );
	ir_block_enter ( made, made.entry );

}

void code::starting_handler ( translation& t, int32_t ended, int32_t place ) {

	const coroutine_state here = t.emissions [ t.emit ].coroutine;
	try_handler everything;
	cleanup_entry held;
	stock::list < operand > none;

	if ( !t.exceptions )
		return;

	everything.flags = IR_CATCH_ANY;
	everything.block = lower_block ( t );
	everything.choice = ++t.emissions [ t.emit ].choices;
	t.emissions [ t.emit ].tries [ 0 ].handlers.push ( everything );
	t.emissions [ t.emit ].tries [ 0 ].done = true;
	held.kind = cleanup_kind::CAUGHT;
	held.address = lower_slot ( t, SUPPORT_CATCH_SIZE, 8 );
	lower_enter ( t, everything.block );
	support_call ( t, SUPPORT_CATCH, held.address, pads_slot ( t ) );

	const stock::list < cleanup_entry > whole = t.emissions [ t.emit ].cleanups;
	int32_t passes = lower_block ( t );
	int32_t asks = lower_block ( t );

	t.emissions [ t.emit ].cleanups.push ( held );
	lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, lower_load ( t, ir_type::I8, here.started ), lower_constant ( t, ir_type::I8, 0 ) ), asks, passes );
	lower_enter ( t, passes );
	tries_raise ( t, SUPPORT_THROW, lower_constant ( t, ir_type::I64, 0 ), lower_constant ( t, ir_type::I64, 0 ) );
	lower_enter ( t, asks );
	t.emissions [ t.emit ].coroutine.resumes.push ( ended );
	lower_store ( t, here.index, lower_constant ( t, ir_type::I32, here.resumes.count ( ) + 1 ) );
	lower_store ( t, here.frame, lower_constant ( t, ir_type::I64, 0 ) );
	t.emissions [ t.emit ].cleanups.clear ( );
	t.emissions [ t.emit ].cleanups.push ( held );
	calls_object ( t, waiting_promise ( t ), "unhandled_exception", none, place );
	cleanup_flush ( t, 0, place );
	cleanup_unwind ( t, 0, place );
	t.emissions [ t.emit ].cleanups = whole;
	lower_jump ( t, here.finish );

}

void code::starting_body ( translation& t, starting_plan& plan, int32_t place ) {

	stock::list < operand > none;

	starting_swap ( t, plan );
	starting_enter ( t, plan, place );

	coroutine_state& here = t.emissions [ t.emit ].coroutine;
	int32_t depth = cleanup_depth ( t );
	int32_t finish = lower_block ( t );
	int32_t ended = lower_block ( t );

	here.depth = depth;
	here.finish = finish;

	if ( t.exceptions ) {

		here.started = lower_flag ( t );
		t.emissions [ t.emit ].tries.emplace ( ).depth = depth;

	}

	waiting_for ( t, calls_object ( t, waiting_promise ( t ), "initial_suspend", none, place ), waiting_kind::FIRST, place );
	cleanup_flush ( t, 0, place );
	t.at = place;
	statements_block ( t );

	if ( lower_open ( t ) && waiting_has ( t, "return_void" ) )
		calls_object ( t, waiting_promise ( t ), "return_void", none, t.at );

	lower_jump ( t, finish );
	starting_handler ( t, ended, place );
	lower_enter ( t, finish );
	waiting_for ( t, calls_object ( t, waiting_promise ( t ), "final_suspend", none, place ), waiting_kind::LAST, place );
	cleanup_flush ( t, 0, place );
	lower_jump ( t, ended );
	lower_enter ( t, ended );
	cleanup_unwind ( t, 0, place );
	lower_return ( t, lower_constant ( t, ir_type::I64, 0 ) );

}

void code::starting_settle ( translation& t, const starting_plan& plan, int32_t body ) {

	int64_t align = plan.frame.align;
	int64_t total = plan.frame.size + align;
	stock::list < ir_instruction >& values = lower_function ( t )->values;

	values [ plan.total ].number = total;
	values [ plan.reach ].number = align + SUSPEND_ORIGIN * 2 - 1;
	values [ plan.mask ].number = -align;
	t.module.functions [ body ].values [ plan.freed ].number = total;

}

void code::starting_function ( translation& t ) {

	int32_t place = t.at;
	int32_t index = t.emit;
	int32_t depth = cleanup_depth ( t );
	starting_plan plan;
	int32_t written = t.emissions [ index ].coroutine.written;
	int32_t promise = starting_possible ( t, written ) ? starting_promise ( t, written ) : 0;

	if ( promise == 0 ) {

		read_skip_balanced ( t );
		return;

	}

	t.emissions [ index ].coroutine.promise_type = promise;
	starting_plan_frame ( t, plan );
	starting_body_symbol ( t, plan );
	starting_given ( t, plan, place );

	int32_t raw = starting_allocate ( t, plan, place );

	if ( raw < 0 ) {

		read_skip_balanced ( t );
		return;

	}

	starting_failed ( t, raw, place );
	plan.reach = lower_constant ( t, ir_type::I64, 0 );
	plan.mask = lower_constant ( t, ir_type::I64, 0 );

	int32_t origin = lower_add ( t, ir_op::AND, ir_type::I64, lower_add ( t, ir_op::ADD, ir_type::I64, raw, plan.reach ), plan.mask );
	int32_t frame = lower_offset ( t, origin, -SUSPEND_ORIGIN );

	t.emissions [ index ].coroutine.frame = frame;
	starting_hold ( t, raw, plan.total, true );
	lower_store ( t, lower_offset ( t, frame, RUNNING_FRAME_RAW ), raw );
	lower_store ( t, lower_offset ( t, frame, RUNNING_FRAME_BODY ), lower_symbol ( t, plan.body ) );
	lower_store ( t, lower_offset ( t, frame, RUNNING_FRAME_RESUME ), lower_symbol ( t, running_resume ( t ) ) );
	lower_store ( t, lower_offset ( t, frame, RUNNING_FRAME_DESTROY ), lower_symbol ( t, running_destroy ( t ) ) );
	lower_store ( t, lower_offset ( t, frame, plan.index ), lower_constant ( t, ir_type::I32, 0 ) );
	starting_parameters ( t, plan, place );
	starting_build_promise ( t, plan, place );
	starting_return ( t, depth, place );

	emission started = t.emissions [ index ];

	starting_body ( t, plan, place );
	statements_end ( t );
	plan.frame.frame = t.emissions [ index ].coroutine.frame;
	plan.frame.index = t.emissions [ index ].coroutine.index;

	int32_t body = t.emissions [ index ].ir;

	suspend_split ( t.module.functions [ body ], t.emissions [ index ].coroutine.resumes, plan.frame );
	started.captured = t.emissions [ index ].captured;
	started.statics = t.emissions [ index ].statics;
	t.emissions [ index ] = started;
	starting_settle ( t, plan, body );

}

void code::starting_co_return ( translation& t ) {

	int32_t place = t.at++;
	int32_t mark = cleanup_mark ( t );
	int32_t named = statements_returned_name ( t, t.at );
	bool nothing = read_mark ( t, ";" );
	stock::list < operand > given;

	if ( !nothing ) {

		operand value = read_mark ( t, "{" ) ? expressions_braced ( t ) : expressions_parse ( t );

		if ( expressions_is_bad ( value ) ) {

			read_skip_statement ( t );
			return;

		}

		value.lvalue = value.lvalue && named < 0;
		nothing = value.kind != operand_kind::BRACED && types_kind ( t.types, value.type ) == type_kind::VOID;

		if ( !nothing )
			given.push ( value );

	}

	read_expect ( t, ";" );

	if ( !waiting_allowed ( t, place ) )
		return;

	calls_object ( t, waiting_promise ( t ), nothing ? "return_void" : "return_value", given, place );
	cleanup_flush ( t, mark, place );
	cleanup_unwind ( t, t.emissions [ t.emit ].coroutine.depth, place );
	lower_jump ( t, t.emissions [ t.emit ].coroutine.finish );

}