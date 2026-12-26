#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/captures/captures.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/lambdas/lambdas.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/mangle/mangle.h"
#include "code/compile/front/statements/blocks/blocks.h"
#include "code/compile/front/statements/construction/construction.h"
#include "code/compile/front/statements/jumps/jumps.h"
#include "code/compile/front/aggregates/aggregates.h"
#include "code/compile/front/bases/bases.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/comparisons/comparisons.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/coroutines/finding/finding.h"
#include "code/compile/front/coroutines/starting/starting.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/defaulted/defaulted.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/exceptions/guards/guards.h"
#include "code/compile/front/exceptions/pads/pads.h"
#include "code/compile/front/expressions/rooms/rooms.h"
#include "code/compile/front/exceptions/tries/tries.h"
#include "code/compile/front/throws/throws.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/plain_c/counted/counted.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/system_layout/shared/shared.h"
#include "code/compile/front/statements/computed/computed.h"
#include "code/compile/front/system_layout/structors/structors.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

int32_t code::statements_begin ( translation& t, int32_t function_index, int32_t outer ) {

	int32_t ir = t.module.functions.count ( );

	t.module.functions.emplace ( );

	int32_t symbol = calls_symbol ( t, function_index );
	const function one = t.functions [ function_index ];
	bool member = calls_is_member ( t, function_index );
	const type_entry type = types_at ( t.types, one.type );
	int32_t result = type.base;
	bool deduce = closures_has_auto ( t, result );

	if ( !deduce && types_is_record ( t.types, result ) )
		scopes_complete ( t, result, one.place );

	calls_check_vector ( t, one.type, member, one.place );

	bool memory = !deduce && passing_in_memory ( t, result, member );
	ir_type returned = deduce ? ir_type::NONE : passing_result ( t, result, member );
	bool guards = t.exceptions && guards_written ( t, function_index );
	bool contains = t.exceptions && !guards && one.made != function_made::THUNK && !throws_function ( t, function_index );
	uint16_t returning = deduce || memory ? 0 : passing_result_flags ( t, result );
	ir_function& made = t.module.functions [ ir ];

	t.module.symbols [ symbol ].function = ir;
	t.module.symbols [ symbol ].defined = true;
	t.module.symbols [ symbol ].kind = ir_symbol_kind::FUNCTION;
	t.module.symbols [ symbol ].section = one.section;
	made.symbol = symbol;
	made.naked = ( one.flags & FUNCTION_NAKED ) != 0;
	made.apart = one.apart;
	made.start = one.body_first >= 0 ? one.body_first : one.place;
	made.place = made.start;

	made.result = returned;
	made.returning = returning;
	made.entry = ir_block_add ( made );
	ir_block_enter ( made, made.entry );

	int32_t index = t.emissions.count ( );
	emission& here = t.emissions.emplace ( );

	here.function = function_index;
	here.ir = ir;
	here.outer = outer;
	here.result_type = result;
	here.written_result = result;
	here.memory_result = memory;
	here.deduce_result = deduce;
	here.passed.system = t.module.system;
	here.passed.processor = t.module.processor;
	here.passed.open = type.variadic;
	here.contains = contains;
	here.has_guards = guards;
	t.emit = index;

	bool linux = t.module.system == os::system_kind::LINUX;
	bool hidden = calls_has_vbases ( t, function_index );
	bool tables = structors_takes_tables ( t, function_index );

	if ( memory && linux )
		t.emissions [ index ].sret = passing_take ( t, passing_result_place ( t, result, member ), true );

	if ( member ) {

		int32_t record_type = t.records [ one.record ].type;

		t.emissions [ index ].this_value = passing_take ( t, passed_shape ( ), true );
		t.emissions [ index ].this_type = types_pointer ( t.types, types_qualified ( t.types, record_type, scopes_object_qualifiers ( one.flags ) & ( TYPES_CONST | TYPES_VOLATILE ) ) );

	}

	if ( tables )
		t.emissions [ index ].given_tables = passing_take ( t, passed_shape ( ), true );

	if ( member && one.this_table >= 0 && one.record >= 0 )
		t.emissions [ index ].this_value = lower_offset ( t, t.emissions [ index ].this_value, -t.records [ one.record ].table_offsets [ one.this_table ] );

	if ( member && t.module.in_memory ) {

		int32_t slot = lower_slot ( t, 8, 8 );

		lower_store ( t, slot, t.emissions [ index ].this_value );
		lower_home ( t, KEYWORD_THIS, t.emissions [ index ].this_type, slot, one.place, true );

	}

	if ( hidden && type.variadic )
		t.emissions [ index ].most_derived = passing_take ( t, passing_flag ( ), true );

	if ( memory && !linux )
		t.emissions [ index ].sret = passing_take ( t, passing_result_place ( t, result, member ), true );

	int32_t scope = scopes_add ( t, scope_kind::PARAMETERS, one.context, -1, function_index );

	t.current = scope;
	t.emissions [ index ].closure_scope = scope;

	int32_t pack_start = t.pack_variables.count ( );
	int32_t first_variable = t.variables.count ( );
	int32_t written = coroutines_written ( t, function_index );
	bool closure_self = ( one.flags & FUNCTION_SELF ) != 0 && t.records [ one.record ].is_lambda;

	t.emissions [ index ].coroutine.written = written;

	for ( int32_t i = 0; i < type.count; i++ ) {

		int32_t name = i < one.parameter_names.count ( ) ? one.parameter_names [ i ] : -1;
		int32_t parameter_type = one.parameter_types.empty ( ) ? t.types.lists [ type.first + i ] : one.parameter_types [ i ];
		bool in_pack = declarations_in_pack ( one.packs, i );
		bool destroyed = !linux && one.made == function_made::WRITTEN && cleanup_needed ( t, parameter_type );
		bool named = name >= 0 || destroyed || in_pack || closure_self || written >= 0 || comparisons_mark ( t, function_index ) != 0 || defaulted_has_body ( t, function_index );
		int32_t value = passing_take ( t, passing_shape ( t, t.types.lists [ type.first + i ] ), named || one.made != function_made::WRITTEN );

		t.emissions [ index ].arrived.push ( value );

		if ( !named )
			continue;

		int32_t variable_index = t.variables.count ( );

		if ( written >= 0 )
			t.emissions [ index ].coroutine.parameters.push ( variable_index );

		variable& made_variable = t.variables.emplace ( );

		made_variable.name = name;
		made_variable.type = parameter_type;
		made_variable.storage = storage_kind::PARAMETER;
		made_variable.emission = index;
		made_variable.place = one.place;

		if ( types_is_reference ( t.types, parameter_type ) ) {

			int32_t slot = lower_slot ( t, 8, 8 );

			lower_store ( t, slot, value );
			t.variables [ variable_index ].address = slot;
			t.variables [ variable_index ].reference = true;

		} else if ( types_is_record ( t.types, parameter_type ) ) {

			t.variables [ variable_index ].address = value;

			if ( !linux )
				cleanup_push ( t, value, parameter_type );

		} else if ( passing_by_address ( t, parameter_type ) ) {

			t.variables [ variable_index ].address = value;

		} else {

			int64_t size = scopes_size ( t, parameter_type );
			int32_t slot = lower_slot ( t, size > 0 ? size : 8, scopes_align ( t, parameter_type ) );

			if ( types_qualifiers ( t.types, parameter_type ) & TYPES_VOLATILE )
				lower_volatile ( t, slot );

			lower_store ( t, slot, value );
			t.variables [ variable_index ].address = slot;

		}

		lower_home ( t, name, parameter_type, t.variables [ variable_index ].address, one.place, true );

		if ( in_pack ) {

			t.pack_variables.push ( variable_index );

			continue;

		}

		if ( name < 0 )
			continue;

		int32_t declared = scopes_declare ( t, scope, name, symbol_kind::VARIABLE );

		t.symbols [ declared ].entity = variable_index;
		t.symbols [ declared ].type = parameter_type;

	}

	if ( hidden && !type.variadic )
		t.emissions [ index ].most_derived = passing_take ( t, passing_flag ( ), true );

	declarations_show_packs ( t, scope, one.packs, pack_start );

	for ( int32_t i = 0; t.c_year > 0 && i < one.parameter_types.count ( ); i++ )
		counted_settle ( t, i < one.spelled_types.count ( ) && counted_is ( t, one.spelled_types [ i ] ) ? one.spelled_types [ i ] : one.parameter_types [ i ] );

	if ( closure_self ) {

		operand self = expressions_variable ( t, first_variable, one.place );
		const type_entry held = types_at ( t.types, self.type );

		t.emissions [ index ].this_type = types_pointer ( t.types, types_qualified ( t.types, t.records [ one.record ].type, held.qualifiers ) );
		t.emissions [ index ].this_value = held.entity == one.record ? self.value : bases_address ( t, self.value, held.entity, one.record );

	}

	return index;

}

void code::statements_end ( translation& t ) {

	for ( const label_entry& one : t.emissions [ t.emit ].labels ) {

		if ( one.defined )
			continue;

		stock::writer message;

		message.add ( "label " ).add ( names_letters ( t.names, one.name ) ).add ( " is used but never defined" );
		read_problem ( t, one.place, message );

	}

	if ( lower_open ( t ) )
		cleanup_unwind ( t, 0, t.at );

	emission& here = t.emissions [ t.emit ];
	ir_function& made = t.module.functions [ here.ir ];

	lower_close_homes ( t, 0, made.start, t.at );

	made.guarded = here.has_arrays;

	if ( here.deduce_result )
		statements_deduce_result ( t, types_builtin ( type_kind::VOID ) );

	statements_place_returned ( t );

	if ( ir_block_open ( made ) )
		statements_run_off ( t, made );

	computed_finish ( t );
	guards_finish ( t );
	pads_finish ( t );
	rooms_finish ( t );

}

void code::statements_run_off ( translation& t, ir_function& made ) {

	const emission& here = t.emissions [ t.emit ];

	if ( types_kind ( t.types, here.result_type ) == type_kind::VOID )
		ir_return ( made, -1 );
	else if ( mangle_starts_program ( t, here.function ) )
		ir_return ( made, ir_constant ( made, lower_type ( t, here.result_type ), 0 ) );
	else if ( t.c_year > 0 )
		ir_return ( made, made.result == ir_type::NONE ? -1 : types_is_floating ( t.types, here.result_type ) ? lower_real ( t, made.result, 0.0 ) : lower_constant ( t, made.result, 0 ) );
	else
		ir_add ( made, ir_op::TRAP, ir_type::NONE );

}

void code::statements_body ( translation& t ) {

	if ( t.emissions [ t.emit ].coroutine.written >= 0 )
		starting_function ( t );
	else
		statements_block ( t );

}

void code::statements_function ( translation& t, int32_t function_index ) {

	replay_state before;
	quiet_state heard;
	int32_t previous = t.emit;

	templates_save ( t, before );
	read_aloud ( t, heard );

	t.discard = false;
	t.pattern = false;
	t.functions [ function_index ].emitted = true;
	int32_t index = statements_begin ( t, function_index, -1 );
	int32_t holder = t.functions [ function_index ].record;

	if ( holder >= 0 && t.records [ holder ].is_lambda ) {

		t.emissions [ index ].closure_record = holder;
		t.packs = t.records [ holder ].packs;
		captures_show ( t, index );

	}

	structors_begin ( t, function_index );

	int32_t attempt = ( t.functions [ function_index ].flags & FUNCTION_TRY ) ? tries_open ( t, t.functions [ function_index ].body_first ) : -1;

	if ( ( t.functions [ function_index ].flags & FUNCTION_CONSTRUCTOR ) != 0 && !defaulted_copies ( t, function_index ) )
		statements_construct ( t, function_index );

	if ( ( t.functions [ function_index ].flags & FUNCTION_DESTRUCTOR ) && t.functions [ function_index ].record >= 0 && !t.records [ t.functions [ function_index ].record ].is_union ) {

		const record owner = t.records [ t.functions [ function_index ].record ];
		int32_t self = t.emissions [ t.emit ].this_value;

		calls_store_vfptr ( t, self, owner.type );

		for ( int32_t b = 0; b < owner.bases.count ( ); b++ ) {

			if ( owner.base_virtual [ b ] )
				continue;

			shared_tables before = shared_enter ( t, t.functions [ function_index ].record, owner.bases [ b ], self, owner.base_offsets [ b ] );

			cleanup_push_part ( t, lower_offset ( t, self, owner.base_offsets [ b ] ), t.records [ owner.bases [ b ] ].type );
			shared_leave ( t, before );

		}

		for ( int32_t index : owner.fields )
			cleanup_push ( t, lower_offset ( t, self, t.fields [ index ].offset ), t.fields [ index ].type );

	}

	if ( comparisons_mark ( t, function_index ) != 0 ) {

		t.at = t.functions [ function_index ].place;
		comparisons_write ( t, function_index );

	} else if ( defaulted_has_body ( t, function_index ) ) {

		t.at = t.functions [ function_index ].place;
		defaulted_write ( t, function_index );

	} else {

		t.at = t.functions [ function_index ].body_first;
		statements_body ( t );

	}

	if ( attempt >= 0 )
		tries_close ( t, attempt, ( t.functions [ function_index ].flags & ( FUNCTION_CONSTRUCTOR | FUNCTION_DESTRUCTOR ) ) != 0 );

	statements_end ( t );
	t.functions [ function_index ].finished = true;
	t.emit = previous;
	read_quiet_again ( t, heard );
	templates_restore ( t, before );

}

void code::statements_lambda ( translation& t, int32_t function_index, int32_t capture_default ) {

	int32_t previous = t.emit;
	bool trial = previous < 0 || t.emissions [ previous ].trial;
	replay_state before;
	quiet_state heard;

	templates_save ( t, before );

	if ( !trial )
		read_aloud ( t, heard );

	t.packs = before.packs;
	t.discard = false;
	t.functions [ function_index ].emitted = true;
	t.functions [ function_index ].asked_by = previous >= 0 ? t.emissions [ previous ].function : -1;
	t.functions [ function_index ].asked_at = t.functions [ function_index ].place;

	int32_t index = statements_begin ( t, function_index, previous );

	t.emissions [ index ].closure_record = t.functions [ function_index ].record;
	t.emissions [ index ].capture_default = capture_default;
	t.emissions [ index ].trial = trial;
	captures_show ( t, index );
	t.at = t.functions [ function_index ].body_first;
	statements_body ( t );
	statements_end ( t );
	t.functions [ function_index ].finished = true;
	t.emit = previous;

	if ( !trial )
		read_quiet_again ( t, heard );

	templates_restore ( t, before );

}