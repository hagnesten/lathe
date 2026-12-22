#include "code/compile/front/coroutines/waiting/waiting.h"
#include "code/compile/front/coroutines/finding/finding.h"
#include "code/compile/front/coroutines/running/running.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/overloads/overloads.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statements/bindings/bindings.h"
#include "code/compile/front/types/types.h"

code::operand code::waiting_promise ( translation& t ) {

	int32_t type = t.emissions [ t.emit ].coroutine.promise_type;

	return calls_self ( lower_offset ( t, t.emissions [ t.emit ].coroutine.frame, RUNNING_FRAME_PROMISE ), type, true, t.at );

}

bool code::waiting_has ( translation& t, const char* name ) {

	const type_entry promise = types_at ( t.types, t.emissions [ t.emit ].coroutine.promise_type );

	return scopes_find_here ( t, t.records [ promise.entity ].members, names_intern ( t.names, name ) ) >= 0;

}

bool code::waiting_allowed ( translation& t, int32_t place ) {

	if ( !coroutines_inside ( t ) ) {

		read_problem ( t, place, "only the body of a function or lambda can suspend it" );
		return false;

	}

	for ( const cleanup_entry& one : t.emissions [ t.emit ].cleanups ) {

		if ( one.kind != cleanup_kind::CAUGHT )
			continue;

		read_problem ( t, place, "a catch handler cannot suspend its function" );
		return false;

	}

	return true;

}

code::operand code::waiting_converted ( translation& t, const operand& given, int32_t place ) {

	operand callee;
	stock::list < operand > none;
	stock::list < operand > arguments;
	int32_t name = names_intern ( t.names, "operator co_await" );
	int32_t plain = types_unqualified ( t.types, given.type );

	if ( types_is_record ( t.types, plain ) ) {

		instances_finish ( t, plain );

		if ( scopes_find_here ( t, t.records [ types_at ( t.types, plain ).entity ].members, name ) >= 0 )
			return calls_object ( t, given, "operator co_await", none, place );

	}

	overload_set found;

	arguments.push ( given );
	callee.kind = operand_kind::OVERLOADS;
	callee.name = name;
	callee.symbol = scopes_find ( t, scopes_enclosing_namespace ( t, t.current ), name );
	callee.type = types_builtin ( type_kind::VOID );
	overloads_gather ( t, callee, nullptr, arguments.data ( ), 1, place, { }, found );
	overloads_gather_associated ( t, callee, arguments.data ( ), 1, place, found );

	return found.candidates.empty ( ) ? given : calls_invoke ( t, callee, arguments, place );

}

code::operand code::waiting_handle ( translation& t, int32_t place ) {

	template_argument promise;
	stock::list < operand > arguments;

	promise.type = t.emissions [ t.emit ].coroutine.promise_type;

	int32_t record = statements_std_class ( t, "coroutine_handle", &promise, 1, place );

	if ( record < 0 ) {

		read_problem ( t, place, "a function that suspends needs std::coroutine_handle; include <coroutine>" );
		return expressions_bad ( );

	}

	arguments.push ( dynamic_value ( types_pointer ( t.types, types_builtin ( type_kind::VOID ) ), t.emissions [ t.emit ].coroutine.frame ) );

	return calls_object ( t, calls_self ( -1, t.records [ record ].type, true, place ), "from_address", arguments, place );

}

void code::waiting_drop ( translation& t, int32_t place ) {

	const stock::list < cleanup_entry > cleanups = t.emissions [ t.emit ].cleanups;
	const stock::list < cleanup_entry > temporaries = t.emissions [ t.emit ].temporaries;

	cleanup_flush ( t, 0, place );

	for ( int32_t i = cleanups.count ( ) - 1; i >= 0; i-- ) {

		t.emissions [ t.emit ].cleanups.cut ( i );
		cleanup_run ( t, cleanups [ i ], -1, place );

	}

	t.emissions [ t.emit ].cleanups = cleanups;
	t.emissions [ t.emit ].temporaries = temporaries;
	lower_return ( t, lower_constant ( t, ir_type::I64, 0 ) );

}

int32_t code::waiting_next ( translation& t, const operand& given, int32_t resumed, int32_t place ) {

	type_kind kind = types_kind ( t.types, given.type );
	stock::list < operand > none;

	if ( kind == type_kind::RECORD )
		return convert_materialize ( t, calls_object ( t, given, "address", none, place ) );

	if ( kind == type_kind::BOOL ) {

		int32_t value = -1;
		int32_t known = -1;
		int32_t leaves = lower_block ( t );

		convert_condition ( t, given, place, value, known );
		lower_branch ( t, known >= 0 ? lower_constant ( t, ir_type::B, known ) : value, leaves, resumed );
		lower_enter ( t, leaves );

	} else if ( kind != type_kind::VOID ) {

		read_problem ( t, place, "await_suspend returns void, bool or a coroutine handle" );

	}

	return lower_constant ( t, ir_type::I64, 0 );

}

bool code::waiting_suspend ( translation& t, const operand& waited, waiting_kind kind, int32_t resumed, int32_t place ) {

	const coroutine_state here = t.emissions [ t.emit ].coroutine;
	int32_t again = lower_block ( t );
	int32_t dropped = lower_block ( t );
	int32_t mark = cleanup_mark ( t );
	stock::list < operand > arguments;

	if ( lower_live ( t ) )
		t.emissions [ t.emit ].coroutine.resumes.push ( again );

	lower_store ( t, here.index, lower_constant ( t, ir_type::I32, here.resumes.count ( ) + 1 ) );

	if ( kind == waiting_kind::LAST )
		lower_store ( t, here.frame, lower_constant ( t, ir_type::I64, 0 ) );

	int32_t first = lower_live ( t ) ? lower_function ( t )->values.count ( ) : 0;

	arguments.push ( waiting_handle ( t, place ) );

	if ( expressions_is_bad ( arguments [ 0 ] ) )
		return false;

	operand result = calls_object ( t, waited, "await_suspend", arguments, place );

	if ( expressions_is_bad ( result ) )
		return false;

	int32_t next = waiting_next ( t, result, resumed, place );

	cleanup_flush ( t, mark, place );
	lower_return ( t, next );

	for ( int32_t i = first; lower_live ( t ) && i < lower_function ( t )->values.count ( ); i++ )
		if ( lower_function ( t )->values [ i ].op == ir_op::SLOT )
			lower_function ( t )->values [ i ].flags |= IR_STACK_ONLY;

	lower_enter ( t, again );
	lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, here.destroying, lower_constant ( t, ir_type::I32, 0 ) ), dropped, resumed );
	lower_enter ( t, dropped );
	waiting_drop ( t, place );

	return true;

}

code::operand code::waiting_for ( translation& t, operand given, waiting_kind kind, int32_t place ) {

	stock::list < operand > none;

	if ( expressions_is_bad ( given ) )
		return given;

	if ( kind == waiting_kind::WRITTEN && waiting_has ( t, "await_transform" ) ) {

		stock::list < operand > arguments;

		arguments.push ( given );
		given = calls_object ( t, waiting_promise ( t ), "await_transform", arguments, place );

	}

	if ( expressions_is_bad ( given ) )
		return given;

	given = waiting_converted ( t, given, place );

	if ( expressions_is_bad ( given ) )
		return given;

	if ( !types_is_record ( t.types, given.type ) ) {

		stock::writer message;

		message.add ( "a value of type " );
		scopes_write_type ( t, given.type, message );
		message.add ( " cannot be awaited" );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	given.lvalue = true;
	given.fresh = false;

	operand ready = calls_object ( t, given, "await_ready", none, place );
	int32_t value = -1;
	int32_t known = -1;
	int32_t suspends = lower_block ( t );
	int32_t resumed = lower_block ( t );

	if ( expressions_is_bad ( ready ) || !convert_condition ( t, ready, place, value, known ) )
		return expressions_bad ( );

	lower_branch ( t, known >= 0 ? lower_constant ( t, ir_type::B, known ) : value, resumed, suspends );
	lower_enter ( t, suspends );

	if ( !waiting_suspend ( t, given, kind, resumed, place ) )
		return expressions_bad ( );

	lower_enter ( t, resumed );

	if ( kind == waiting_kind::FIRST )
		lower_store ( t, t.emissions [ t.emit ].coroutine.started, lower_constant ( t, ir_type::I8, 1 ) );

	return calls_object ( t, given, "await_resume", none, place );

}

code::operand code::waiting_await ( translation& t ) {

	int32_t place = t.at++;
	operand given = expressions_unary ( t );

	return waiting_allowed ( t, place ) ? waiting_for ( t, given, waiting_kind::WRITTEN, place ) : expressions_bad ( );

}

code::operand code::waiting_yield ( translation& t ) {

	int32_t place = t.at++;
	stock::list < operand > arguments;

	arguments.push ( read_mark ( t, "{" ) ? expressions_braced ( t ) : expressions_assignment ( t ) );

	if ( expressions_is_bad ( arguments [ 0 ] ) || !waiting_allowed ( t, place ) )
		return expressions_bad ( );

	return waiting_for ( t, calls_object ( t, waiting_promise ( t ), "yield_value", arguments, place ), waiting_kind::YIELDED, place );

}