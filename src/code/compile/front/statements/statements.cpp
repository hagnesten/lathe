#include "code/compile/front/statements/statements.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/declarations/declarations.h"
#include "code/compile/front/expressions/expressions.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/statics/statics.h"
#include "code/compile/front/bases/bases.h"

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

void code::statements_leave ( translation& t, int32_t value, int32_t mark, int32_t skip, int32_t place ) {

	cleanup_flush ( t, mark, place );

	if ( t.emit >= 0 && lower_open ( t ) ) {

		stock::list < cleanup_entry > live = t.emissions [ t.emit ].cleanups;

		for ( int32_t i = live.count ( ) - 1; i >= 0; i-- )
			if ( live [ i ].address != skip )
				cleanup_destroy_as ( t, live [ i ].address, live [ i ].type, live [ i ].part, place );

	}

	lower_return ( t, value );

}

int32_t code::statements_shared_depth ( const stock::list < cleanup_entry >& a, const stock::list < cleanup_entry >& b ) {

	int32_t depth = 0;

	while ( depth < a.count ( ) && depth < b.count ( ) && a [ depth ].address == b [ depth ].address )
		depth++;

	return depth;

}

void code::statements_goto ( translation& t, int32_t name, int32_t place ) {

	int32_t block = statements_label ( t, name, place, false );

	if ( t.emit < 0 || block < 0 )
		return;

	for ( const label_entry& one : t.emissions [ t.emit ].labels ) {

		if ( one.name != name || !one.defined )
			continue;

		stock::list < cleanup_entry > live = t.emissions [ t.emit ].cleanups;

		cleanup_unwind_list ( t, live, statements_shared_depth ( live, one.live ), place );
		lower_jump ( t, block );

		return;

	}

	if ( t.emissions [ t.emit ].cleanups.empty ( ) ) {

		lower_jump ( t, block );

		return;

	}

	int32_t trampoline = lower_block ( t );
	pending_goto made;

	made.name = name;
	made.block = trampoline;
	made.live = t.emissions [ t.emit ].cleanups;
	t.emissions [ t.emit ].gotos.push ( made );
	lower_jump ( t, trampoline );

}

int32_t code::statements_label ( translation& t, int32_t name, int32_t place, bool defining ) {

	if ( t.emit < 0 )
		return -1;

	for ( int32_t i = 0; i < t.emissions [ t.emit ].labels.count ( ); i++ ) {

		label_entry& one = t.emissions [ t.emit ].labels [ i ];

		if ( one.name != name )
			continue;

		if ( defining && one.defined ) {

			stock::writer message;

			message.add ( "label " ).add ( names_letters ( t.names, name ) ).add ( " is defined twice" );
			read_problem ( t, place, message );

		}

		if ( defining )
			t.emissions [ t.emit ].labels [ i ].defined = true;

		return t.emissions [ t.emit ].labels [ i ].block;

	}

	int32_t block = lower_block ( t );
	label_entry& made = t.emissions [ t.emit ].labels.emplace ( );

	made.name = name;
	made.block = block;
	made.place = place;
	made.defined = defining;

	return block;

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

void code::statements_block ( translation& t ) {

	if ( !read_expect ( t, "{" ) )
		return;

	int32_t saved = t.current;

	t.current = scopes_add ( t, scope_kind::BLOCK, t.current, -1, -1 );

	while ( !read_end ( t ) && !read_mark ( t, "}" ) ) {

		int32_t before = t.at;

		statements_one ( t );

		if ( t.at == before )
			t.at++;

	}

	cleanup_leave_scope ( t, t.current, true, t.at );
	read_expect ( t, "}" );
	t.current = saved;

}

void code::statements_one ( translation& t ) {

	if ( !read_step ( t ) || !read_enter ( t ) ) {

		read_leave ( t );

		return;

	}

	read_attributes ( t );

	int32_t place = t.at;
	const piece& one = read_peek ( t );

	if ( piece_mark ( one, "{" ) ) {

		statements_block ( t );

	} else if ( piece_mark ( one, ";" ) ) {

		t.at++;

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_IF ) {

		statements_if ( t );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_WHILE ) {

		statements_while ( t );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_DO ) {

		statements_do ( t );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_FOR ) {

		statements_for ( t );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_SWITCH ) {

		statements_switch ( t );

	} else if ( one.kind == token_kind::NAME && ( one.name == KEYWORD_CASE || one.name == KEYWORD_DEFAULT ) ) {

		statements_case ( t );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_RETURN ) {

		statements_return ( t );

	} else if ( one.kind == token_kind::NAME && ( one.name == KEYWORD_BREAK || one.name == KEYWORD_CONTINUE ) ) {

		bool is_break = one.name == KEYWORD_BREAK;
		emission& here = t.emissions [ t.emit ];

		t.at++;

		if ( is_break ? here.breaks.empty ( ) : here.continues.empty ( ) ) {

			read_problem ( t, place, is_break ? "break is not inside a loop or a switch" : "continue is not inside a loop" );

		} else {

			int32_t target = is_break ? here.breaks.back ( ) : here.continues.back ( );
			int32_t depth = is_break ? here.break_depths.back ( ) : here.continue_depths.back ( );

			cleanup_unwind ( t, depth, place );
			lower_jump ( t, target );

		}

		read_expect ( t, ";" );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_GOTO ) {

		t.at++;

		int32_t target = t.at;
		int32_t name = read_name ( t );

		if ( name < 0 ) {

			read_problem ( t, target, "goto needs the name of a label" );
			read_skip_statement ( t );

		} else {

			statements_goto ( t, name, target );
			read_expect ( t, ";" );

		}

	} else if ( one.kind == token_kind::NAME && ( one.name == KEYWORD_TRY || one.name == KEYWORD_ASM || one.name == KEYWORD_CO_RETURN || one.name == KEYWORD_CO_YIELD ) ) {

		read_problem ( t, place, one.name == KEYWORD_TRY ? "exceptions are not supported: errors are return values" : one.name == KEYWORD_ASM ? "use __asm { } for inline assembly" : "coroutines are not supported yet" );
		read_skip_statement ( t );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_STATIC_ASSERT ) {

		declarations_static_assert ( t );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_USING ) {

		declarations_using ( t );

	} else if ( one.kind == token_kind::NAME && one.name >= KEYWORD_FINAL && read_mark ( t, ":", 1 ) && !read_mark ( t, "::", 1 ) ) {

		int32_t block = statements_label ( t, one.name, place, true );

		t.at += 2;
		lower_jump ( t, block );

		for ( int32_t i = 0; t.emit >= 0 && i < t.emissions [ t.emit ].gotos.count ( ); i++ ) {

			if ( t.emissions [ t.emit ].gotos [ i ].name != one.name )
				continue;

			pending_goto waiting = t.emissions [ t.emit ].gotos [ i ];

			t.emissions [ t.emit ].gotos.remove ( i-- );
			lower_enter ( t, waiting.block );
			cleanup_unwind_list ( t, waiting.live, statements_shared_depth ( waiting.live, t.emissions [ t.emit ].cleanups ), place );
			lower_jump ( t, block );

		}

		lower_enter ( t, block );

		if ( t.emit >= 0 )
			for ( label_entry& made : t.emissions [ t.emit ].labels )
				if ( made.name == one.name )
					made.live = t.emissions [ t.emit ].cleanups;

	} else if ( statements_starts_declaration ( t ) ) {

		statements_declaration ( t );

	} else {

		int32_t mark = cleanup_mark ( t );
		operand value = expressions_parse ( t );

		if ( expressions_is_bad ( value ) || !read_expect ( t, ";" ) )
			read_skip_statement ( t );

		cleanup_flush ( t, mark, place );

	}

	read_leave ( t );

}

bool code::statements_starts_declaration ( translation& t ) {

	const piece& one = read_peek ( t );

	if ( one.kind != token_kind::NAME && !piece_mark ( one, "::" ) )
		return false;

	if ( one.kind == token_kind::NAME && one.name >= 0 && one.name < KEYWORD_FINAL )
		return qualify_starts_type ( t );

	int32_t start = t.at;
	int32_t type = 0;

	if ( !qualify_type ( t, type ) ) {

		t.at = start;

		return false;

	}

	bool declaration = false;
	const piece& next = read_peek ( t );

	if ( next.kind == token_kind::NAME && next.name >= KEYWORD_FINAL ) {

		declaration = true;

	} else if ( piece_mark ( next, "*" ) || piece_mark ( next, "&" ) || piece_mark ( next, "&&" ) ) {

		const piece& after = read_peek ( t, 1 );

		declaration = ( after.kind == token_kind::NAME && ( after.name >= KEYWORD_FINAL || after.name == KEYWORD_CONST ) ) || piece_mark ( after, "*" ) || piece_mark ( after, "&" );

	} else if ( piece_mark ( next, "(" ) ) {

		declaration = read_mark ( t, "*", 1 ) || read_mark ( t, "&", 1 );

	} else if ( next.kind == token_kind::NAME && next.name == KEYWORD_CONST ) {

		declaration = true;

	}

	t.at = start;

	return declaration;

}

int32_t code::statements_local ( translation& t, int32_t name, int32_t type, int32_t place ) {

	int64_t size = scopes_size ( t, type );

	if ( size < 0 ) {

		scopes_complete ( t, type, place );
		size = 8;

	}

	int32_t index = t.variables.count ( );
	variable& made = t.variables.emplace ( );

	made.name = name;
	made.type = type;
	made.storage = storage_kind::LOCAL;
	made.emission = t.emit;
	made.place = place;
	made.address = lower_slot ( t, size, scopes_align ( t, type ) );

	if ( types_kind ( t.types, type ) == type_kind::ARRAY && t.emit >= 0 )
		t.emissions [ t.emit ].has_arrays = true;

	if ( name >= 0 ) {

		int32_t declared = scopes_declare ( t, t.current, name, symbol_kind::VARIABLE );

		t.symbols [ declared ].entity = index;
		t.symbols [ declared ].type = type;

	}

	return index;

}

int32_t code::statements_adopt ( translation& t, int32_t name, int32_t type, const operand& value, int32_t place ) {

	if ( value.kind == operand_kind::ADDRESS && !value.lvalue && types_is_record ( t.types, type ) && convert_same_unqualified ( t, value.type, type ) ) {

		int32_t index = t.variables.count ( );
		variable& made = t.variables.emplace ( );

		made.name = name;
		made.type = type;
		made.storage = storage_kind::LOCAL;
		made.emission = t.emit;
		made.place = place;
		made.address = value.value;

		if ( name >= 0 ) {

			int32_t declared = scopes_declare ( t, t.current, name, symbol_kind::VARIABLE );

			t.symbols [ declared ].entity = index;
			t.symbols [ declared ].type = type;

		}

		cleanup_release ( t, value.value );
		cleanup_push ( t, value.value, type );

		return index;

	}

	int32_t index = statements_local ( t, name, type, place );
	init_place at;

	at.address = t.variables [ index ].address;
	initialize_from ( t, at, type, value, place );
	cleanup_push ( t, t.variables [ index ].address, type );

	return index;

}

int32_t code::statements_bind_reference ( translation& t, int32_t name, int32_t type, const operand& value, int32_t place ) {

	int32_t referred = types_referred ( t.types, type );
	int32_t address = -1;
	int64_t offset = 0;

	if ( expressions_is_bad ( value ) )
		return -1;

	if ( value.kind == operand_kind::ADDRESS && ( value.lvalue || types_is_const ( t.types, referred ) || types_kind ( t.types, type ) == type_kind::RVALUE ) && convert_base_offset ( t, value.type, referred, false, offset ) ) {

		if ( types_is_const ( t.types, value.type ) && !types_is_const ( t.types, referred ) ) {

			read_problem ( t, place, "this reference would drop const" );

			return -1;

		}

		address = convert_base_address ( t, value.value, value.type, referred );

	} else if ( value.kind == operand_kind::ADDRESS && convert_same_unqualified ( t, value.type, referred ) ) {

		if ( !value.lvalue && types_kind ( t.types, type ) == type_kind::REFERENCE && !types_is_const ( t.types, referred ) ) {

			read_problem ( t, place, "a reference that is not const cannot bind to a temporary" );

			return -1;

		}

		if ( types_is_const ( t.types, value.type ) && !types_is_const ( t.types, referred ) ) {

			read_problem ( t, place, "this reference would drop const" );

			return -1;

		}

		address = value.value;

		if ( !value.lvalue && cleanup_release ( t, address ) )
			cleanup_push ( t, address, referred );

	} else {

		if ( types_kind ( t.types, type ) == type_kind::REFERENCE && !types_is_const ( t.types, referred ) ) {

			read_problem ( t, place, "a reference that is not const needs a value of its own type" );

			return -1;

		}

		operand temporary = expressions_temporary ( t, referred, place );

		if ( expressions_is_bad ( temporary ) )
			return -1;

		expressions_store ( t, temporary.value, referred, value, place );
		address = temporary.value;

	}

	int32_t index = t.variables.count ( );
	variable& made = t.variables.emplace ( );

	made.name = name;
	made.type = type;
	made.storage = storage_kind::LOCAL;
	made.emission = t.emit;
	made.place = place;
	made.reference = true;
	made.address = lower_slot ( t, 8, 8 );
	lower_store ( t, t.variables [ index ].address, address );

	if ( name >= 0 ) {

		int32_t declared = scopes_declare ( t, t.current, name, symbol_kind::VARIABLE );

		t.symbols [ declared ].entity = index;
		t.symbols [ declared ].type = type;

	}

	return index;

}

void code::statements_declaration ( translation& t ) {

	specifiers given;
	int32_t place = t.at;

	if ( !declarations_specifiers ( t, given ) ) {

		read_skip_statement ( t );

		return;

	}

	if ( ( given.is_static || given.is_thread_local ) && given.type != 0 && !given.is_typedef ) {

		statics_local ( t, given );

		return;

	}

	if ( given.type == 0 ) {

		read_problem ( t, place, "expected a type" );
		read_skip_statement ( t );

		return;

	}

	if ( read_take_mark ( t, ";" ) )
		return;

	bool is_auto = types_kind ( t.types, types_unqualified ( t.types, given.type ) ) == type_kind::AUTO;

	for ( ;; ) {

		if ( is_auto && ( read_mark ( t, "[" ) || ( ( read_mark ( t, "&" ) || read_mark ( t, "&&" ) ) && read_mark ( t, "[", 1 ) ) ) ) {

			bool by_reference = !read_mark ( t, "[" );

			if ( by_reference )
				t.at++;

			statements_structured ( t, by_reference, nullptr, place );

			return;

		}

		declarator named;

		if ( !declarations_declarator ( t, given.type, named, false ) ) {

			read_skip_statement ( t );

			return;

		}

		if ( given.is_typedef ) {

			int32_t made = scopes_declare ( t, t.current, named.name, symbol_kind::TYPE );

			t.symbols [ made ].type = named.type;

		} else if ( types_kind ( t.types, named.type ) == type_kind::FUNCTION ) {

			read_problem ( t, named.place, "local function declarations are not supported" );

		} else {

			int32_t made = -1;
			int32_t mark = cleanup_mark ( t );
			bool fine = statements_variable ( t, named, made );

			cleanup_flush ( t, mark, named.place );

			if ( !fine ) {

				read_skip_statement ( t );

				return;

			}

		}

		if ( read_failed ( t ) ) {

			read_skip_statement ( t );

			return;

		}

		if ( read_take_mark ( t, "," ) )
			continue;

		if ( !read_expect ( t, ";" ) )
			read_skip_statement ( t );

		return;

	}

}

bool code::statements_variable ( translation& t, const declarator& named, int32_t& made ) {

	int32_t type = named.type;
	const type_entry shape = types_at ( t.types, type );
	int32_t inner = types_referred ( t.types, type );
	bool deduced = types_kind ( t.types, types_unqualified ( t.types, inner ) ) == type_kind::AUTO;

	made = -1;

	if ( deduced || types_is_reference ( t.types, type ) ) {

		operand value;

		if ( read_take_mark ( t, "=" ) ) {

			value = read_mark ( t, "{" ) ? expressions_bad ( ) : expressions_assignment ( t );

		} else if ( read_take_mark ( t, "{" ) ) {

			value = expressions_assignment ( t );
			read_expect ( t, "}" );

		} else {

			read_problem ( t, named.place, deduced ? "auto needs a value to start from" : "a reference needs a value to refer to" );

		}

		if ( expressions_is_bad ( value ) )
			return false;

		if ( !deduced ) {

			made = statements_bind_reference ( t, named.name, type, value, named.place );

		} else if ( shape.kind == type_kind::REFERENCE || shape.kind == type_kind::RVALUE ) {

			bool keep_const = types_is_const ( t.types, inner );
			int32_t referred = types_qualified ( t.types, value.type, keep_const ? TYPES_CONST : 0 );

			if ( shape.kind == type_kind::RVALUE && !value.lvalue )
				made = statements_adopt ( t, named.name, types_unqualified ( t.types, value.type ), value, named.place );
			else
				made = statements_bind_reference ( t, named.name, types_reference ( t.types, referred ), value, named.place );

		} else {

			operand plain = types_is_record ( t.types, value.type ) ? value : convert_value ( t, value );
			int32_t made_type = types_unqualified ( t.types, plain.type );

			if ( value.kind == operand_kind::OVERLOADS ) {

				read_problem ( t, named.place, "auto cannot hold a function name yet" );

				return false;

			}

			if ( types_is_const ( t.types, inner ) )
				made_type = types_qualified ( t.types, made_type, TYPES_CONST );

			made = statements_adopt ( t, named.name, made_type, plain, named.place );

		}

		return true;

	}

	if ( shape.kind == type_kind::ARRAY && shape.length < 0 ) {

		int64_t length = initialize_unsized_length ( t );

		if ( length <= 0 ) {

			read_problem ( t, named.place, "an array without a size needs values to count" );

			return false;

		}

		type = types_array ( t.types, shape.base, length );

	}

	made = statements_local ( t, named.name, type, named.place );
	initialize_local ( t, t.variables [ made ].address, type, named.place );
	cleanup_push ( t, t.variables [ made ].address, type );

	return true;

}

int32_t code::statements_std_template ( translation& t, const char* name ) {

	if ( t.std_scope < 0 )
		return -1;

	int32_t found = scopes_find_here ( t, t.std_scope, names_intern ( t.names, name ) );

	if ( found < 0 || t.symbols [ found ].kind != symbol_kind::TEMPLATE )
		return -1;

	return t.symbols [ found ].entity;

}

void code::statements_bind_tuple ( translation& t, const stock::list < int32_t >& names, const stock::list < int32_t >& places, const operand& whole, int32_t place ) {

	int32_t type = types_unqualified ( t.types, whole.type );
	const type_entry shape = types_at ( t.types, type );
	uint8_t qualifiers = types_at ( t.types, whole.type ).qualifiers;

	if ( shape.kind == type_kind::ARRAY ) {

		if ( shape.length != names.count ( ) ) {

			read_problem ( t, place, "the number of names does not match the array" );

			return;

		}

		int64_t size = scopes_size ( t, shape.base );

		for ( int32_t i = 0; i < names.count ( ); i++ ) {

			operand element;

			element.kind = operand_kind::ADDRESS;
			element.lvalue = true;
			element.type = shape.base;
			element.value = lower_offset ( t, whole.value, i * size );
			statements_bind_reference ( t, names [ i ], types_reference ( t.types, shape.base ), element, places [ i ] );

		}

		return;

	}

	if ( shape.kind != type_kind::RECORD ) {

		read_problem ( t, place, "structured bindings need an array or a class" );

		return;

	}

	int32_t size_template = statements_std_template ( t, "tuple_size" );
	int32_t count = -1;

	if ( size_template >= 0 ) {

		stock::list < template_argument > raw;
		stock::list < template_argument > arguments;
		template_argument one;

		one.kind = argument_kind::TYPE;
		one.type = type;
		raw.push ( one );

		if ( templates_normalize ( t, size_template, raw, arguments, place ) ) {

			int32_t size_type = templates_instantiate ( t, size_template, arguments.data ( ), arguments.count ( ), place );
			const type_entry& size_shape = types_at ( t.types, size_type );

			if ( size_shape.kind == type_kind::RECORD && t.records [ size_shape.entity ].complete ) {

				int32_t found = scopes_find_here ( t, t.records [ size_shape.entity ].members, names_intern ( t.names, "value" ) );

				if ( found >= 0 && ( t.symbols [ found ].kind == symbol_kind::ENUMERATOR || t.symbols [ found ].kind == symbol_kind::VALUE ) )
					count = static_cast < int32_t > ( t.symbols [ found ].value );

			}

		}

	}

	if ( count < 0 ) {

		const record& made = t.records [ shape.entity ];

		if ( made.fields.count ( ) != names.count ( ) ) {

			read_problem ( t, place, "the number of names does not match the class's fields" );

			return;

		}

		for ( int32_t i = 0; i < names.count ( ); i++ ) {

			const field member = t.fields [ t.records [ shape.entity ].fields [ i ] ];
			operand element;

			element.kind = operand_kind::ADDRESS;
			element.lvalue = true;
			element.type = types_qualified ( t.types, member.type, qualifiers );
			element.value = lower_offset ( t, whole.value, member.offset );
			statements_bind_reference ( t, names [ i ], types_reference ( t.types, element.type ), element, places [ i ] );

		}

		return;

	}

	if ( count != names.count ( ) ) {

		stock::writer message;

		message.add ( "this binds " ).number ( names.count ( ) ).add ( " names but the type has " ).number ( count ).add ( " parts" );
		read_problem ( t, place, message );

		return;

	}

	int32_t element_template = statements_std_template ( t, "tuple_element" );
	int32_t get_name = names_intern ( t.names, "get" );
	int32_t getter = scopes_find_here ( t, t.records [ shape.entity ].members, get_name );

	if ( element_template < 0 || getter < 0 || t.symbols [ getter ].kind != symbol_kind::TEMPLATE ) {

		read_problem ( t, place, "a tuple-like class needs std::tuple_element and a member get < i > ( )" );

		return;

	}

	for ( int32_t i = 0; i < count; i++ ) {

		stock::list < template_argument > raw;
		stock::list < template_argument > arguments;
		template_argument index;
		template_argument whole_type;

		index.kind = argument_kind::VALUE;
		index.type = types_builtin ( type_kind::ULLONG );
		index.value = i;
		whole_type.kind = argument_kind::TYPE;
		whole_type.type = type;
		raw.push ( index );
		raw.push ( whole_type );

		if ( !templates_normalize ( t, element_template, raw, arguments, place ) )
			return;

		int32_t element_record = templates_instantiate ( t, element_template, arguments.data ( ), arguments.count ( ), place );
		const type_entry& element_shape = types_at ( t.types, element_record );

		if ( element_shape.kind != type_kind::RECORD ) {

			read_problem ( t, place, "std::tuple_element has no definition for this type" );

			return;

		}

		int32_t found = scopes_find_here ( t, t.records [ element_shape.entity ].members, names_intern ( t.names, "type" ) );

		if ( found < 0 || t.symbols [ found ].kind != symbol_kind::TYPE ) {

			read_problem ( t, place, "std::tuple_element has no type member" );

			return;

		}

		int32_t element_type = t.symbols [ found ].type;
		operand callee;
		stock::list < operand > none;
		template_argument explicit_index = index;

		callee.kind = operand_kind::OVERLOADS;
		callee.symbol = getter;
		callee.object = whole.value;
		callee.object_type = whole.type;
		callee.type = types_builtin ( type_kind::VOID );
		callee.explicit_first = types_store_arguments ( t.types, &explicit_index, 1 );
		callee.explicit_count = 1;

		operand got = calls_invoke ( t, callee, none, places [ i ] );

		if ( expressions_is_bad ( got ) )
			return;

		int32_t reference = types_is_reference ( t.types, element_type ) ? types_reference ( t.types, types_referred ( t.types, element_type ) ) : types_reference ( t.types, types_qualified ( t.types, element_type, TYPES_CONST ) );

		if ( !types_is_reference ( t.types, element_type ) && got.kind == operand_kind::ADDRESS )
			got.lvalue = true;

		statements_bind_reference ( t, names [ i ], reference, got, places [ i ] );

	}

}

void code::statements_structured ( translation& t, bool by_reference, const operand* given, int32_t place ) {

	stock::list < int32_t > names;
	stock::list < int32_t > places;

	t.at++;

	while ( !read_end ( t ) && !read_mark ( t, "]" ) ) {

		places.push ( t.at );

		int32_t name = read_name ( t );

		if ( name < 0 ) {

			read_skip_statement ( t );

			return;

		}

		names.push ( name );

		if ( !read_take_mark ( t, "," ) )
			break;

	}

	if ( !read_expect ( t, "]" ) || names.empty ( ) ) {

		read_skip_statement ( t );

		return;

	}

	operand value;

	if ( given ) {

		value = *given;

	} else if ( read_take_mark ( t, "=" ) ) {

		value = expressions_assignment ( t );

	} else if ( read_take_mark ( t, "{" ) ) {

		value = expressions_assignment ( t );
		read_expect ( t, "}" );

	} else {

		read_problem ( t, place, "structured bindings need a value" );
		read_skip_statement ( t );

		return;

	}

	if ( expressions_is_bad ( value ) ) {

		if ( !given )
			read_skip_statement ( t );

		return;

	}

	operand whole = value;

	if ( by_reference ) {

		if ( value.kind != operand_kind::ADDRESS ) {

			read_problem ( t, place, "auto& [ ] needs a value with an address" );

			return;

		}

	} else if ( !( value.kind == operand_kind::ADDRESS && !value.lvalue ) ) {

		operand copy = expressions_temporary ( t, value.type, place );

		if ( expressions_is_bad ( copy ) )
			return;

		expressions_store ( t, copy.value, copy.type, value, place );
		whole = copy;

	}

	whole.lvalue = true;
	statements_bind_tuple ( t, names, places, whole, place );

	if ( !given )
		read_expect ( t, ";" );

}

code::operand code::statements_condition_value ( translation& t, bool init ) {

	int32_t close = read_close_of ( t, t.at - 1 );
	bool opened = false;

	for ( int32_t k = t.at; init && k < close; k++ ) {

		const piece& one = t.tokens [ k ];

		if ( piece_mark ( one, "(" ) || piece_mark ( one, "[" ) || piece_mark ( one, "{" ) ) {

			k = read_close_of ( t, k );

			continue;

		}

		if ( !piece_mark ( one, ";" ) )
			continue;

		t.current = scopes_add ( t, scope_kind::BLOCK, t.current, -1, -1 );
		opened = true;
		statements_one ( t );

		break;

	}

	if ( !statements_starts_declaration ( t ) )
		return expressions_parse ( t );

	if ( !opened )
		t.current = scopes_add ( t, scope_kind::BLOCK, t.current, -1, -1 );

	specifiers given;
	declarator named;
	int32_t place = t.at;
	int32_t made = -1;

	if ( !declarations_specifiers ( t, given ) || !declarations_declarator ( t, given.type, named, false ) )
		return expressions_bad ( );

	if ( !read_mark ( t, "=" ) && !read_mark ( t, "{" ) ) {

		read_problem ( t, named.place, "a declaration in a condition needs a value" );

		return expressions_bad ( );

	}

	if ( !statements_variable ( t, named, made ) || made < 0 )
		return expressions_bad ( );

	return expressions_variable ( t, made, place );

}

bool code::statements_condition ( translation& t, int32_t& value, int32_t& known ) {

	int32_t place = t.at;

	if ( !read_expect ( t, "(" ) )
		return false;

	int32_t mark = cleanup_mark ( t );
	operand condition = statements_condition_value ( t, true );

	if ( !read_expect ( t, ")" ) || expressions_is_bad ( condition ) )
		return false;

	bool fine = convert_condition ( t, condition, place, value, known );

	cleanup_flush ( t, mark, place );

	return fine;

}

void code::statements_if ( translation& t ) {

	int32_t place = t.at;

	t.at++;

	bool constant = read_take ( t, KEYWORD_CONSTEXPR );
	int32_t value = -1;
	int32_t known = -1;
	int32_t saved = t.current;

	if ( !statements_condition ( t, value, known ) ) {

		statements_one ( t );

		if ( read_take ( t, KEYWORD_ELSE ) )
			statements_one ( t );

		t.current = saved;

		return;

	}

	if ( constant && known < 0 )
		read_problem ( t, place, "if constexpr needs a constant condition" );

	if ( known >= 0 ) {

		bool discard = t.discard;

		t.discard = discard || known == 0;
		statements_one ( t );
		t.discard = discard;

		if ( read_take ( t, KEYWORD_ELSE ) ) {

			t.discard = discard || known == 1;
			statements_one ( t );
			t.discard = discard;

		}

		if ( t.current != saved )
			cleanup_leave_scope ( t, t.current, true, t.at );

		t.current = saved;

		return;

	}

	int32_t yes = lower_block ( t );
	int32_t no = lower_block ( t );
	int32_t done = lower_block ( t );

	lower_branch ( t, value, yes, no );
	lower_enter ( t, yes );
	statements_one ( t );
	lower_jump ( t, done );
	lower_enter ( t, no );

	if ( read_take ( t, KEYWORD_ELSE ) )
		statements_one ( t );

	lower_jump ( t, done );
	lower_enter ( t, done );

	if ( t.current != saved )
		cleanup_leave_scope ( t, t.current, true, t.at );

	t.current = saved;

}

void code::statements_loop_body ( translation& t, int32_t exit, int32_t step ) {

	if ( t.emit < 0 ) {

		statements_one ( t );

		return;

	}

	int32_t depth = cleanup_depth ( t );

	statements_loop_body_at ( t, exit, step, depth, depth );

}

void code::statements_loop_body_at ( translation& t, int32_t exit, int32_t step, int32_t break_depth, int32_t continue_depth ) {

	if ( t.emit < 0 ) {

		statements_one ( t );

		return;

	}

	t.emissions [ t.emit ].breaks.push ( exit );
	t.emissions [ t.emit ].continues.push ( step );
	t.emissions [ t.emit ].break_depths.push ( break_depth );
	t.emissions [ t.emit ].continue_depths.push ( continue_depth );
	statements_one ( t );
	t.emissions [ t.emit ].breaks.pop ( );
	t.emissions [ t.emit ].continues.pop ( );
	t.emissions [ t.emit ].break_depths.pop ( );
	t.emissions [ t.emit ].continue_depths.pop ( );

}

void code::statements_while ( translation& t ) {

	t.at++;

	int32_t head = lower_block ( t );
	int32_t body = lower_block ( t );
	int32_t exit = lower_block ( t );

	lower_jump ( t, head );
	lower_enter ( t, head );

	int32_t value = -1;
	int32_t known = -1;
	int32_t saved = t.current;
	int32_t before = cleanup_depth ( t );

	if ( !statements_condition ( t, value, known ) ) {

		statements_one ( t );
		t.current = saved;

		return;

	}

	if ( known >= 0 )
		lower_jump ( t, known ? body : exit );
	else
		lower_branch ( t, value, body, exit );

	bool discard = t.discard;

	t.discard = discard || known == 0;
	lower_enter ( t, body );
	statements_loop_body_at ( t, exit, head, cleanup_depth ( t ), before );

	if ( t.current != saved )
		cleanup_leave_scope ( t, t.current, false, t.at );

	lower_jump ( t, head );
	t.discard = discard;
	lower_enter ( t, exit );

	if ( t.current != saved )
		cleanup_leave_scope ( t, t.current, true, t.at );

	t.current = saved;

}

void code::statements_do ( translation& t ) {

	t.at++;

	int32_t body = lower_block ( t );
	int32_t test = lower_block ( t );
	int32_t exit = lower_block ( t );

	lower_jump ( t, body );
	lower_enter ( t, body );
	statements_loop_body ( t, exit, test );
	lower_jump ( t, test );
	lower_enter ( t, test );

	if ( !read_take ( t, KEYWORD_WHILE ) ) {

		read_problem ( t, t.at, "expected while after the body of do" );
		read_skip_statement ( t );

		return;

	}

	int32_t value = -1;
	int32_t known = -1;
	int32_t saved = t.current;

	if ( statements_condition ( t, value, known ) ) {

		if ( known >= 0 )
			lower_jump ( t, known ? body : exit );
		else
			lower_branch ( t, value, body, exit );

	}

	t.current = saved;
	read_expect ( t, ";" );
	lower_enter ( t, exit );

}

void code::statements_for ( translation& t ) {

	t.at++;

	if ( !read_mark ( t, "(" ) ) {

		read_expect ( t, "(" );
		read_skip_statement ( t );

		return;

	}

	int32_t open = t.at;
	int32_t close = read_close_of ( t, open );
	int32_t colon = -1;

	for ( int32_t at = open + 1; at < close; at++ ) {

		const piece& one = t.tokens [ at ];

		if ( piece_mark ( one, "(" ) || piece_mark ( one, "[" ) || piece_mark ( one, "{" ) ) {

			at = read_close_of ( t, at );

			continue;

		}

		if ( piece_mark ( one, ";" ) )
			break;

		if ( piece_mark ( one, ":" ) ) {

			colon = at;

			break;

		}

	}

	int32_t saved = t.current;

	t.current = scopes_add ( t, scope_kind::BLOCK, t.current, -1, -1 );

	if ( colon >= 0 ) {

		statements_range_for ( t, open + 1, colon, close );
		cleanup_leave_scope ( t, t.current, true, t.at );
		t.current = saved;

		return;

	}

	t.at = open + 1;

	if ( !read_take_mark ( t, ";" ) ) {

		if ( statements_starts_declaration ( t ) )
			statements_declaration ( t );
		else {

			expressions_parse ( t );
			read_expect ( t, ";" );

		}

	}

	int32_t head = lower_block ( t );
	int32_t body = lower_block ( t );
	int32_t step = lower_block ( t );
	int32_t exit = lower_block ( t );
	int32_t known = 1;

	lower_jump ( t, head );
	lower_enter ( t, head );

	if ( !read_mark ( t, ";" ) ) {

		int32_t place = t.at;
		operand condition = expressions_parse ( t );
		int32_t value = -1;

		known = -1;

		if ( convert_condition ( t, condition, place, value, known ) && known < 0 )
			lower_branch ( t, value, body, exit );

	}

	if ( known >= 0 )
		lower_jump ( t, known ? body : exit );

	read_expect ( t, ";" );

	int32_t step_first = t.at;

	t.at = close + 1;

	bool discard = t.discard;

	t.discard = discard || known == 0;
	lower_enter ( t, body );
	statements_loop_body ( t, exit, step );
	lower_jump ( t, step );
	lower_enter ( t, step );

	int32_t after = t.at;

	t.at = step_first;

	if ( t.at < close )
		expressions_parse ( t );

	if ( t.at != close )
		read_problem ( t, t.at, "expected ) after the step of for" );

	t.at = after;
	lower_jump ( t, head );
	t.discard = discard;
	lower_enter ( t, exit );
	cleanup_leave_scope ( t, t.current, true, t.at );
	t.current = saved;

}

void code::statements_declare_from ( translation& t, int32_t declaration, const operand& value ) {

	specifiers given;
	int32_t place = declaration;

	t.at = declaration;

	if ( !declarations_specifiers ( t, given ) || given.type == 0 ) {

		read_problem ( t, place, "expected a declaration before :" );

		return;

	}

	bool is_auto = types_kind ( t.types, types_unqualified ( t.types, given.type ) ) == type_kind::AUTO;

	if ( is_auto && ( read_mark ( t, "[" ) || ( ( read_mark ( t, "&" ) || read_mark ( t, "&&" ) ) && read_mark ( t, "[", 1 ) ) ) ) {

		bool by_reference = !read_mark ( t, "[" );

		if ( by_reference )
			t.at++;

		statements_structured ( t, by_reference, &value, place );

		return;

	}

	declarator named;

	if ( !declarations_declarator ( t, given.type, named, false ) )
		return;

	int32_t type = named.type;
	int32_t inner = types_referred ( t.types, type );
	bool deduced = types_kind ( t.types, types_unqualified ( t.types, inner ) ) == type_kind::AUTO;

	if ( types_is_reference ( t.types, type ) ) {

		int32_t referred = deduced ? types_qualified ( t.types, value.type, types_is_const ( t.types, inner ) ? TYPES_CONST : 0 ) : inner;

		statements_bind_reference ( t, named.name, types_reference ( t.types, referred ), value, named.place );

		return;

	}

	if ( deduced ) {

		operand plain = types_is_record ( t.types, value.type ) ? value : convert_value ( t, value );
		int32_t made_type = types_unqualified ( t.types, plain.type );

		if ( types_is_const ( t.types, inner ) )
			made_type = types_qualified ( t.types, made_type, TYPES_CONST );

		statements_adopt ( t, named.name, made_type, plain, named.place );

		return;

	}

	int32_t index = statements_local ( t, named.name, type, named.place );
	init_place at;

	at.address = t.variables [ index ].address;
	initialize_from ( t, at, type, value, named.place );

}

void code::statements_range_for ( translation& t, int32_t declaration, int32_t colon, int32_t close ) {

	int32_t place = colon;

	t.at = colon + 1;

	operand range = expressions_parse ( t );

	if ( t.at != close )
		read_problem ( t, t.at, "expected ) after the range of for" );

	t.at = close + 1;

	if ( expressions_is_bad ( range ) ) {

		statements_one ( t );

		return;

	}

	const type_entry shape = types_at ( t.types, types_unqualified ( t.types, range.type ) );
	int32_t begin_variable = -1;
	int32_t end_variable = -1;
	bool pointers = false;

	if ( shape.kind == type_kind::ARRAY ) {

		operand first = convert_value ( t, range );
		operand last = expressions_arithmetic ( t, mark_of ( "+" ), first, convert_constant ( types_builtin ( type_kind::LLONG ), shape.length ), place );

		begin_variable = statements_adopt ( t, -1, first.type, first, place );
		end_variable = statements_adopt ( t, -1, last.type, last, place );
		pointers = true;

	} else if ( shape.kind == type_kind::RECORD ) {

		operand object = convert_address ( t, range );

		if ( !range.lvalue && range.kind == operand_kind::ADDRESS )
			object.lvalue = true;

		object.lvalue = true;

		int32_t begin_name = names_intern ( t.names, "begin" );
		int32_t end_name = names_intern ( t.names, "end" );
		int32_t begin_found = scopes_find_here ( t, t.records [ shape.entity ].members, begin_name );
		int32_t end_found = scopes_find_here ( t, t.records [ shape.entity ].members, end_name );

		if ( begin_found < 0 || end_found < 0 ) {

			read_problem ( t, place, "a range for needs begin ( ) and end ( ) on this class" );
			statements_one ( t );

			return;

		}

		operand callee;
		stock::list < operand > none;

		callee.kind = operand_kind::OVERLOADS;
		callee.object = object.value;
		callee.object_type = object.type;
		callee.type = types_builtin ( type_kind::VOID );
		callee.symbol = begin_found;

		operand first = calls_invoke ( t, callee, none, place );

		callee.symbol = end_found;

		operand last = calls_invoke ( t, callee, none, place );

		if ( expressions_is_bad ( first ) || expressions_is_bad ( last ) ) {

			statements_one ( t );

			return;

		}

		pointers = types_is_pointer ( t.types, convert_value ( t, first ).type );
		begin_variable = statements_adopt ( t, -1, types_unqualified ( t.types, pointers ? convert_value ( t, first ).type : first.type ), pointers ? convert_value ( t, first ) : first, place );
		end_variable = statements_adopt ( t, -1, types_unqualified ( t.types, pointers ? convert_value ( t, last ).type : last.type ), pointers ? convert_value ( t, last ) : last, place );

	} else {

		read_problem ( t, place, "a range for needs an array or a class with begin and end" );
		statements_one ( t );

		return;

	}

	int32_t head = lower_block ( t );
	int32_t body = lower_block ( t );
	int32_t step = lower_block ( t );
	int32_t exit = lower_block ( t );

	lower_jump ( t, head );
	lower_enter ( t, head );

	operand current = expressions_variable ( t, begin_variable, place );
	operand last = expressions_variable ( t, end_variable, place );
	operand differs;

	if ( pointers ) {

		differs = expressions_compare ( t, mark_of ( "!=" ), current, last, place );

	} else {

		operand pair [ 2 ] = { current, last };
		bool found = false;

		differs = expressions_overloaded ( t, mark_of ( "!=" ), pair, 2, place, found );

		if ( !found )
			read_problem ( t, place, "the iterator has no != operator" );

	}

	int32_t value = -1;
	int32_t known = -1;

	if ( expressions_is_bad ( differs ) || !convert_condition ( t, differs, place, value, known ) ) {

		statements_one ( t );

		return;

	}

	if ( known >= 0 )
		lower_jump ( t, known ? body : exit );
	else
		lower_branch ( t, value, body, exit );

	lower_enter ( t, body );

	int32_t saved = t.current;
	int32_t after = t.at;
	int32_t before = cleanup_depth ( t );

	t.current = scopes_add ( t, scope_kind::BLOCK, t.current, -1, -1 );

	operand element = expressions_dereference ( t, expressions_variable ( t, begin_variable, place ), place );

	if ( !expressions_is_bad ( element ) )
		statements_declare_from ( t, declaration, element );

	t.at = after;
	statements_loop_body_at ( t, exit, step, before, before );
	cleanup_leave_scope ( t, t.current, true, t.at );
	t.current = saved;
	lower_jump ( t, step );
	lower_enter ( t, step );

	operand moving = expressions_variable ( t, begin_variable, place );

	expressions_increment ( t, moving, true, false, place );
	lower_jump ( t, head );
	lower_enter ( t, exit );

}

void code::statements_switch ( translation& t ) {

	int32_t place = t.at;

	t.at++;

	if ( !read_expect ( t, "(" ) ) {

		read_skip_statement ( t );

		return;

	}

	int32_t saved = t.current;
	operand given = convert_value ( t, statements_condition_value ( t, true ) );

	read_expect ( t, ")" );

	if ( expressions_is_bad ( given ) || !( types_is_integer ( t.types, given.type ) || types_kind ( t.types, given.type ) == type_kind::ENUM ) ) {

		if ( !expressions_is_bad ( given ) )
			read_problem ( t, place, "switch needs an integer or an enum" );

		statements_one ( t );
		t.current = saved;

		return;

	}

	int32_t type = convert_promote ( t, given.type );
	operand value = convert_arithmetic ( t, given, type );
	int32_t dispatch = lower_block ( t );
	int32_t exit = lower_block ( t );
	switch_state& state = t.switches.emplace ( );

	state.type = type;
	state.emission = t.emit;
	lower_jump ( t, dispatch );
	lower_enter ( t, lower_block ( t ) );

	if ( t.emit >= 0 ) {

		t.emissions [ t.emit ].breaks.push ( exit );
		t.emissions [ t.emit ].break_depths.push ( cleanup_depth ( t ) );

	}

	statements_one ( t );

	if ( t.emit >= 0 ) {

		t.emissions [ t.emit ].breaks.pop ( );
		t.emissions [ t.emit ].break_depths.pop ( );

	}

	lower_jump ( t, exit );
	lower_enter ( t, dispatch );

	switch_state done = stock::move ( t.switches.back ( ) );

	t.switches.pop ( );

	int32_t fallback = done.fallback >= 0 ? done.fallback : exit;

	if ( value.kind == operand_kind::CONSTANT ) {

		int32_t target = fallback;

		for ( int32_t i = 0; i < done.values.count ( ); i++ )
			if ( done.values [ i ] == value.number )
				target = done.blocks [ i ];

		lower_jump ( t, target );

	} else {

		ir_type ir = lower_type ( t, type );

		for ( int32_t i = 0; i < done.values.count ( ); i++ ) {

			int32_t next = lower_block ( t );

			lower_branch ( t, lower_add ( t, ir_op::EQ, ir_type::B, value.value, lower_constant ( t, ir, done.values [ i ] ) ), done.blocks [ i ], next );
			lower_enter ( t, next );

		}

		lower_jump ( t, fallback );

	}

	lower_enter ( t, exit );

	if ( t.current != saved )
		cleanup_leave_scope ( t, t.current, true, t.at );

	t.current = saved;

}

void code::statements_case ( translation& t ) {

	int32_t place = t.at;
	bool is_default = read_is ( t, KEYWORD_DEFAULT );

	t.at++;

	if ( t.switches.empty ( ) || t.switches.back ( ).emission != t.emit ) {

		read_problem ( t, place, is_default ? "default is not inside a switch" : "case is not inside a switch" );
		read_skip_to ( t, ":" );
		read_take_mark ( t, ":" );

		return;

	}

	int64_t number = 0;

	if ( !is_default ) {

		operand value;

		if ( !expressions_constant ( t, value ) ) {

			read_skip_to ( t, ":" );
			read_take_mark ( t, ":" );

			return;

		}

		number = convert_arithmetic ( t, value, t.switches.back ( ).type ).number;

	}

	read_expect ( t, ":" );

	int32_t block = lower_block ( t );

	lower_jump ( t, block );
	lower_enter ( t, block );

	switch_state& state = t.switches.back ( );

	if ( is_default ) {

		if ( state.fallback >= 0 && block >= 0 )
			read_problem ( t, place, "a switch has two defaults" );

		state.fallback = block;

		return;

	}

	if ( state.values.has ( number ) && block >= 0 )
		read_problem ( t, place, "this case value is used twice" );

	state.values.push ( number );
	state.blocks.push ( block );

}

void code::statements_return ( translation& t ) {

	int32_t place = t.at;

	t.at++;

	if ( t.emit < 0 ) {

		read_skip_statement ( t );

		return;

	}

	int32_t index = t.emit;
	int32_t mark = cleanup_mark ( t );

	if ( read_take_mark ( t, ";" ) ) {

		if ( t.emissions [ index ].deduce_result ) {

			t.emissions [ index ].deduce_result = false;
			t.emissions [ index ].result_type = types_builtin ( type_kind::VOID );

		}

		if ( types_kind ( t.types, t.emissions [ index ].result_type ) != type_kind::VOID )
			read_problem ( t, place, "this function must return a value" );

		statements_leave ( t, -1, mark, -1, place );

		return;

	}

	operand value;

	place = t.at;

	if ( read_mark ( t, "{" ) ) {

		if ( t.emissions [ index ].deduce_result || !types_is_record ( t.types, t.emissions [ index ].result_type ) ) {

			read_problem ( t, place, "return { } needs a class result" );
			read_skip_statement ( t );

			return;

		}

		value = expressions_temporary ( t, t.emissions [ index ].result_type, place );

		init_place at;

		at.address = value.value;
		initialize_braced ( t, at, value.type, place );

	} else {

		value = expressions_parse ( t );

	}

	read_expect ( t, ";" );

	if ( expressions_is_bad ( value ) )
		return;

	emission& here = t.emissions [ index ];

	if ( here.deduce_result ) {

		if ( types_is_record ( t.types, value.type ) ) {

			read_problem ( t, place, "a lambda that returns a class needs -> type" );

			return;

		}

		operand plain = convert_value ( t, value );

		here.deduce_result = false;
		here.result_type = types_unqualified ( t.types, plain.type );
		t.module.functions [ here.ir ].result = calls_result_type ( t, here.result_type, true );

		const type_entry type = types_at ( t.types, t.functions [ here.function ].type );
		stock::list < int32_t > parameters;

		parameters.add ( t.types.lists.data ( ) + type.first, type.count );
		t.functions [ here.function ].type = types_function ( t.types, here.result_type, parameters.data ( ), parameters.count ( ), false );

	}

	int32_t result = t.emissions [ index ].result_type;

	if ( types_kind ( t.types, result ) == type_kind::VOID ) {

		if ( types_kind ( t.types, value.type ) != type_kind::VOID )
			read_problem ( t, place, "a void function cannot return a value" );

		statements_leave ( t, -1, mark, -1, place );

		return;

	}

	if ( types_is_reference ( t.types, result ) ) {

		if ( value.kind != operand_kind::ADDRESS || !convert_same_unqualified ( t, value.type, types_referred ( t.types, result ) ) ) {

			read_problem ( t, place, "this function returns a reference and needs a value with an address" );

			return;

		}

		statements_leave ( t, value.value, mark, -1, place );

		return;

	}

	if ( types_is_record ( t.types, result ) ) {

		if ( !convert_same_unqualified ( t, value.type, result ) && initialize_constructors ( t, result ) >= 0 ) {

			operand made = expressions_temporary ( t, types_unqualified ( t.types, result ), place );
			stock::list < operand > arguments;

			arguments.push ( value );

			if ( expressions_is_bad ( made ) || !initialize_construct ( t, made.value, made.type, arguments, true, place ) )
				return;

			value = made;

		}

		if ( !convert_same_unqualified ( t, value.type, result ) ) {

			stock::writer message;

			message.add ( "cannot return " );
			scopes_write_type ( t, value.type, message );
			message.add ( " from a function that returns " );
			scopes_write_type ( t, result, message );
			read_problem ( t, place, message );

			return;

		}

		operand source = convert_address ( t, value );
		ir_function* into = lower_function ( t );
		bool local = into && source.value >= 0 && ( into->values [ source.value ].op == ir_op::SLOT || into->values [ source.value ].op == ir_op::PARAMETER );

		cleanup_release ( t, source.value );

		if ( t.emissions [ index ].memory_result ) {

			if ( value.lvalue && !local ) {

				initialize_copy ( t, t.emissions [ index ].sret, value, result, place );
				statements_leave ( t, t.emissions [ index ].sret, mark, -1, place );

				return;

			}

			lower_copy ( t, t.emissions [ index ].sret, source.value, scopes_size ( t, result ) );
			statements_leave ( t, t.emissions [ index ].sret, mark, source.value, place );

			return;

		}

		statements_leave ( t, lower_load ( t, calls_abi_type ( t, result ), source.value ), mark, source.value, place );

		return;

	}

	operand converted = convert_to ( t, value, result, place, false );

	if ( !expressions_is_bad ( converted ) )
		statements_leave ( t, convert_materialize ( t, converted ), mark, -1, place );

}