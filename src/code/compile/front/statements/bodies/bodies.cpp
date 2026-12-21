#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/statements/blocks/blocks.h"
#include "code/compile/front/bases/bases.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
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
	bool deduce = types_kind ( t.types, result ) == type_kind::AUTO;

	if ( !deduce && types_is_record ( t.types, result ) )
		scopes_complete ( t, result, one.place );

	bool memory = !deduce && calls_memory_result ( t, result, member );
	ir_function& made = t.module.functions [ ir ];

	t.module.symbols [ symbol ].function = ir;
	t.module.symbols [ symbol ].defined = true;
	t.module.symbols [ symbol ].kind = ir_symbol_kind::FUNCTION;
	made.symbol = symbol;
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

	if ( here.deduce_result ) {

		here.deduce_result = false;
		here.result_type = types_builtin ( type_kind::VOID );
		made.result = ir_type::NONE;

		const type_entry type = types_at ( t.types, t.functions [ here.function ].type );
		stock::list < int32_t > parameters;

		parameters.add ( t.types.lists.data ( ) + type.first, type.count );
		t.functions [ here.function ].type = types_function ( t.types, here.result_type, parameters.data ( ), parameters.count ( ), false );

	}

	if ( !ir_block_open ( made ) )
		return;

	if ( types_kind ( t.types, here.result_type ) == type_kind::VOID )
		ir_return ( made, -1 );
	else
		ir_add ( made, ir_op::TRAP, ir_type::NONE );

}

void code::statements_function ( translation& t, int32_t function_index ) {

	stock::list < pack_index > packs;
	int32_t at = 0;
	int32_t current = 0;
	bool pattern = false;
	bool angle = false;
	int32_t split = -1;
	bool discard = false;
	int32_t previous = t.emit;

	templates_save ( t, packs, at, current, pattern, angle, split, discard );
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
	templates_restore ( t, packs, at, current, pattern, angle, split, discard );

}

void code::statements_base_part ( translation& t, const init_place& inner, int32_t base, const stock::list < int32_t >& names, const stock::list < int32_t >& starts, const stock::list < int32_t >& places, int32_t place ) {

	int32_t base_type = t.records [ base ].type;
	bool virtual_bases = !t.records [ base ].vbases.empty ( );
	int32_t found = -1;

	for ( int32_t i = 0; i < names.count ( ) && found < 0; i++ )
		if ( names [ i ] == t.records [ base ].name )
			found = i;

	if ( found < 0 ) {

		if ( initialize_needs_code ( t, base_type ) )
			initialize_part ( t, inner, base_type, place );

		return;

	}

	t.at = starts [ found ];

	if ( read_mark ( t, "{" ) && !virtual_bases ) {

		initialize_list ( t, inner, base_type, true, places [ found ] );

		return;

	}

	stock::list < operand > arguments;

	if ( read_mark ( t, "{" ) ? !initialize_braced_arguments ( t, arguments ) : !expressions_arguments ( t, arguments ) )
		return;

	if ( initialize_constructors ( t, base_type ) >= 0 ) {

		t.part_next = true;
		initialize_construct ( t, initialize_address ( t, inner ), base_type, arguments, false, places [ found ] );

	} else if ( arguments.empty ( ) && virtual_bases ) {

		initialize_zero ( t, inner, t.records [ base ].nv_size );
		initialize_part ( t, inner, base_type, places [ found ] );

	} else if ( arguments.empty ( ) ) {

		initialize_value ( t, inner, base_type, places [ found ] );

	} else if ( arguments.count ( ) == 1 && virtual_bases && convert_same_unqualified ( t, arguments [ 0 ].type, base_type ) ) {

		initialize_copy_part ( t, initialize_address ( t, inner ), arguments [ 0 ], base_type, places [ found ] );

	} else if ( arguments.count ( ) == 1 && !virtual_bases ) {

		initialize_from ( t, inner, base_type, arguments [ 0 ], places [ found ] );

	} else {

		read_problem ( t, places [ found ], "a base without constructors takes one value in ( )" );

	}

}

void code::statements_construct ( translation& t, int32_t function_index ) {

	const function one = t.functions [ function_index ];
	const record owner = t.records [ one.record ];
	stock::list < int32_t > names;
	stock::list < int32_t > starts;
	stock::list < int32_t > places;
	init_place at;

	at.address = t.emissions [ t.emit ].this_value;

	if ( one.inits_first >= 0 ) {

		t.at = one.inits_first;

		while ( t.at < one.inits_end && !read_end ( t ) ) {

			int32_t place = t.at;
			int32_t name = read_name ( t );

			if ( name < 0 || ( !read_mark ( t, "(" ) && !read_mark ( t, "{" ) ) ) {

				read_problem ( t, place, "expected a member's name and its value in ( ) or { }" );

				break;

			}

			names.push ( name );
			starts.push ( t.at );
			places.push ( place );
			read_skip_balanced ( t );
			read_take_mark ( t, "..." );

			if ( !read_take_mark ( t, "," ) )
				break;

		}

	}

	for ( int32_t i = 0; i < names.count ( ); i++ ) {

		if ( names [ i ] != owner.name )
			continue;

		stock::list < operand > arguments;

		if ( names.count ( ) != 1 )
			read_problem ( t, places [ i ], "a constructor that hands its work to another constructor may not initialize anything else" );

		t.at = starts [ i ];

		if ( read_mark ( t, "(" ) ? expressions_arguments ( t, arguments ) : initialize_braced_arguments ( t, arguments ) ) {

			t.flag_next = t.emissions [ t.emit ].most_derived;
			initialize_construct ( t, at.address, owner.type, arguments, false, places [ i ] );

		}

		return;

	}

	if ( !owner.vbases.empty ( ) && t.emissions [ t.emit ].most_derived >= 0 && lower_live ( t ) ) {

		int32_t build = lower_block ( t );
		int32_t after = lower_block ( t );

		lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, t.emissions [ t.emit ].most_derived, lower_constant ( t, ir_type::I32, 0 ) ), build, after );
		lower_enter ( t, build );
		bases_store_vbptrs ( t, at.address, one.record );

		for ( int32_t i = 0; i < owner.vbases.count ( ); i++ )
			statements_base_part ( t, initialize_at ( at, owner.vbase_offsets [ i ] ), owner.vbases [ i ], names, starts, places, one.place );

		lower_jump ( t, after );
		lower_enter ( t, after );

	}

	for ( int32_t b = 0; b < owner.bases.count ( ); b++ )
		if ( !owner.base_virtual [ b ] )
			statements_base_part ( t, initialize_at ( at, owner.base_offsets [ b ] ), owner.bases [ b ], names, starts, places, one.place );

	calls_store_vfptr ( t, at.address, owner.type );

	for ( int32_t i = 0; i < names.count ( ); i++ ) {

		stock::writer message;
		bool base = false;

		for ( int32_t b : owner.bases )
			base = base || t.records [ b ].name == names [ i ];

		for ( int32_t b : owner.vbases )
			base = base || t.records [ b ].name == names [ i ];

		if ( !base && scopes_field ( t, one.record, names [ i ] ) < 0 ) {

			message.add ( names_letters ( t.names, names [ i ] ) ).add ( " is not a member of " );
			scopes_write_type ( t, owner.type, message );
			read_problem ( t, places [ i ], message );

		}

		for ( int32_t j = 0; j < i; j++ ) {

			if ( names [ j ] != names [ i ] )
				continue;

			message.clear ( );
			message.add ( names_letters ( t.names, names [ i ] ) ).add ( " is initialized twice" );
			read_problem ( t, places [ i ], message );

		}

	}

	for ( int32_t index : owner.fields ) {

		const field member = t.fields [ index ];
		init_place inner = initialize_at ( at, member.offset );
		int32_t found = -1;

		for ( int32_t i = 0; i < names.count ( ) && found < 0; i++ )
			if ( names [ i ] == member.name )
				found = i;

		if ( found >= 0 ) {

			t.at = starts [ found ];

			if ( read_mark ( t, "{" ) ) {

				initialize_list ( t, inner, member.type, true, places [ found ] );

			} else {

				stock::list < operand > arguments;

				if ( !expressions_arguments ( t, arguments ) )
					continue;

				if ( initialize_constructors ( t, member.type ) >= 0 )
					initialize_construct ( t, initialize_address ( t, inner ), member.type, arguments, false, places [ found ] );
				else if ( arguments.empty ( ) )
					initialize_value ( t, inner, member.type, places [ found ] );
				else if ( arguments.count ( ) == 1 )
					initialize_from ( t, inner, member.type, arguments [ 0 ], places [ found ] );
				else
					read_problem ( t, places [ found ], "a member that is not a class with constructors takes one value in ( )" );

			}

		} else if ( member.init_first >= 0 ) {

			initialize_member ( t, at, one.record, index, one.place );

		} else if ( initialize_needs_code ( t, member.type ) ) {

			initialize_default ( t, inner, member.type, one.place );

		}

		if ( owner.is_union && ( found >= 0 || member.init_first >= 0 ) )
			break;

	}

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