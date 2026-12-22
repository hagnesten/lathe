#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/statements/blocks/blocks.h"
#include "code/compile/front/statements/construction/construction.h"
#include "code/compile/front/statements/jumps/jumps.h"
#include "code/compile/front/aggregates/aggregates.h"
#include "code/compile/front/bases/bases.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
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

	bool memory = !deduce && calls_memory_result ( t, result, member );
	ir_function& made = t.module.functions [ ir ];

	t.module.symbols [ symbol ].function = ir;
	t.module.symbols [ symbol ].defined = true;
	t.module.symbols [ symbol ].kind = ir_symbol_kind::FUNCTION;
	t.module.symbols [ symbol ].section = one.section;
	made.symbol = symbol;
	made.naked = ( one.flags & FUNCTION_NAKED ) != 0;
	made.line = t.tokens [ one.body_first >= 0 ? one.body_first : one.place ].line;

	bool hidden = calls_has_vbases ( t, function_index );
	int32_t hidden_at = -1;

	if ( member )
		made.parameters.push ( ir_type::I64 );

	if ( hidden && type.variadic ) {

		hidden_at = made.parameters.count ( );
		made.parameters.push ( ir_type::I32 );

	}

	if ( memory )
		made.parameters.push ( ir_type::I64 );

	for ( int32_t i = 0; i < type.count; i++ )
		made.parameters.push ( calls_abi_type ( t, t.types.lists [ type.first + i ] ) );

	if ( hidden && !type.variadic ) {

		hidden_at = made.parameters.count ( );
		made.parameters.push ( ir_type::I32 );

	}

	made.result = deduce ? ir_type::NONE : calls_result_type ( t, result, member );
	made.entry = ir_block_add ( made );
	ir_block_enter ( made, made.entry );

	int32_t index = t.emissions.count ( );
	emission& here = t.emissions.emplace ( );

	here.function = function_index;
	here.ir = ir;
	here.outer = outer;
	here.result_type = result;
	here.memory_result = memory;
	here.deduce_result = deduce;
	t.emit = index;

	int32_t next = 0;

	if ( member ) {

		int32_t record_type = t.records [ one.record ].type;

		t.emissions [ index ].this_value = ir_parameter ( t.module.functions [ ir ], 0 );
		t.emissions [ index ].this_type = types_pointer ( t.types, types_qualified ( t.types, record_type, ( one.flags & FUNCTION_CONST ) ? TYPES_CONST : 0 ) );
		next = 1;

	}

	if ( member && one.this_table >= 0 && one.record >= 0 )
		t.emissions [ index ].this_value = lower_offset ( t, t.emissions [ index ].this_value, -t.records [ one.record ].table_offsets [ one.this_table ] );

	if ( hidden_at >= 0 )
		t.emissions [ index ].most_derived = ir_parameter ( t.module.functions [ ir ], hidden_at );

	if ( hidden_at == next )
		next++;

	if ( memory )
		t.emissions [ index ].sret = ir_parameter ( t.module.functions [ ir ], next++ );

	int32_t scope = scopes_add ( t, scope_kind::PARAMETERS, one.context, -1, function_index );

	t.current = scope;
	t.emissions [ index ].closure_scope = scope;

	int32_t pack_start = t.pack_variables.count ( );

	for ( int32_t i = 0; i < type.count; i++ ) {

		int32_t name = i < one.parameter_names.count ( ) ? one.parameter_names [ i ] : -1;
		int32_t parameter_type = t.types.lists [ type.first + i ];
		int32_t value = ir_parameter ( t.module.functions [ ir ], next + i );
		bool in_pack = one.pack_name >= 0 && i >= one.pack_first && i < one.pack_first + one.pack_count;

		if ( name < 0 && !in_pack )
			continue;

		int32_t variable_index = t.variables.count ( );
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

			int64_t size = scopes_size ( t, parameter_type );

			if ( !calls_by_address ( t, parameter_type ) ) {

				int32_t slot = lower_slot ( t, size, scopes_align ( t, parameter_type ) );

				lower_store ( t, slot, value );
				t.variables [ variable_index ].address = slot;

			} else {

				t.variables [ variable_index ].address = value;

			}

			cleanup_push ( t, t.variables [ variable_index ].address, parameter_type );

		} else if ( calls_by_address ( t, parameter_type ) ) {

			t.variables [ variable_index ].address = value;

		} else {

			int64_t size = scopes_size ( t, parameter_type );
			int32_t slot = lower_slot ( t, size > 0 ? size : 8, scopes_align ( t, parameter_type ) );

			lower_store ( t, slot, value );
			t.variables [ variable_index ].address = slot;

		}

		if ( in_pack ) {

			t.pack_variables.push ( variable_index );

			continue;

		}

		int32_t declared = scopes_declare ( t, scope, name, symbol_kind::VARIABLE );

		t.symbols [ declared ].entity = variable_index;
		t.symbols [ declared ].type = parameter_type;

	}

	if ( one.pack_name >= 0 ) {

		int32_t declared = scopes_declare ( t, scope, one.pack_name, symbol_kind::PARAMETER_PACK );

		t.symbols [ declared ].first = pack_start;
		t.symbols [ declared ].count = t.pack_variables.count ( ) - pack_start;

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

	made.guarded = here.has_arrays;

	if ( here.deduce_result )
		statements_deduce_result ( t, types_builtin ( type_kind::VOID ) );

	statements_place_returned ( t );

	if ( !ir_block_open ( made ) )
		return;

	if ( types_kind ( t.types, here.result_type ) == type_kind::VOID )
		ir_return ( made, -1 );
	else
		ir_add ( made, ir_op::TRAP, ir_type::NONE );

}

void code::statements_function ( translation& t, int32_t function_index ) {

	replay_state before;
	int32_t previous = t.emit;

	templates_save ( t, before );
	t.discard = false;
	t.pattern = false;
	t.functions [ function_index ].emitted = true;
	statements_begin ( t, function_index, -1 );

	if ( t.functions [ function_index ].flags & FUNCTION_CONSTRUCTOR )
		statements_construct ( t, function_index );

	if ( ( t.functions [ function_index ].flags & FUNCTION_DESTRUCTOR ) && t.functions [ function_index ].record >= 0 && !t.records [ t.functions [ function_index ].record ].is_union ) {

		const record owner = t.records [ t.functions [ function_index ].record ];
		int32_t self = t.emissions [ t.emit ].this_value;

		calls_store_vfptr ( t, self, owner.type );

		for ( int32_t b = 0; b < owner.bases.count ( ); b++ )
			if ( !owner.base_virtual [ b ] )
				cleanup_push_part ( t, lower_offset ( t, self, owner.base_offsets [ b ] ), t.records [ owner.bases [ b ] ].type );

		for ( int32_t index : owner.fields )
			cleanup_push ( t, lower_offset ( t, self, t.fields [ index ].offset ), t.fields [ index ].type );

	}

	t.at = t.functions [ function_index ].body_first;
	statements_block ( t );
	statements_end ( t );
	t.functions [ function_index ].finished = true;
	t.emit = previous;
	templates_restore ( t, before );

}

void code::statements_lambda ( translation& t, int32_t function_index, int32_t record_index, stock::list < int32_t >& captures, int32_t capture_default ) {

	int32_t previous = t.emit;
	int32_t current = t.current;
	bool discard = t.discard;

	t.discard = false;

	int32_t index = statements_begin ( t, function_index, previous );

	t.emissions [ index ].closure_record = record_index;
	t.emissions [ index ].capture_default = capture_default;

	for ( int32_t i = 0; i < captures.count ( ); i += 3 ) {

		if ( captures [ i ] < 0 ) {

			const field slot = t.fields [ captures [ i + 1 ] ];

			t.emissions [ index ].this_field = slot.offset;
			t.emissions [ index ].copies_this = captures [ i + 2 ] == 2;
			t.emissions [ index ].outer_this_type = captures [ i + 2 ] == 2 ? types_pointer ( t.types, slot.type ) : slot.type;

			continue;

		}

		const variable outer = t.variables [ captures [ i ] ];
		bool by_reference = captures [ i + 2 ] != 0;
		int32_t referred = types_referred ( t.types, outer.type );
		int32_t made_index = t.variables.count ( );
		variable& made = t.variables.emplace ( );

		made.name = outer.name;
		made.type = by_reference ? types_reference ( t.types, referred ) : types_qualified ( t.types, referred, TYPES_CONST );
		made.storage = storage_kind::CAPTURE;
		made.emission = index;
		made.reference = by_reference;
		made.number = t.fields [ captures [ i + 1 ] ].offset;
		made.place = outer.place;

		int32_t declared = scopes_declare ( t, t.emissions [ index ].closure_scope, outer.name, symbol_kind::VARIABLE );

		t.symbols [ declared ].entity = made_index;
		t.symbols [ declared ].type = t.variables [ made_index ].type;

	}

	t.at = t.functions [ function_index ].body_first;
	statements_block ( t );
	statements_end ( t );
	t.functions [ function_index ].body_end = t.at;
	t.functions [ function_index ].emitted = true;

	for ( int32_t value : t.emissions [ index ].captured )
		captures.push ( value );

	t.emit = previous;
	t.current = current;
	t.discard = discard;

}