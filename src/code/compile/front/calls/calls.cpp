#include "code/compile/front/calls/calls.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/constants/constants.h"
#include "code/compile/front/comparisons/comparisons.h"
#include "code/compile/front/bases/bases.h"
#include "code/compile/front/mangle/mangle.h"
#include "code/compile/front/rtti/rtti.h"

bool code::calls_is_member ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	return one.record >= 0 && ( one.flags & FUNCTION_STATIC ) == 0;

}

bool code::calls_by_address ( translation& t, int32_t type ) {

	if ( !types_is_record ( t.types, type ) )
		return false;

	int64_t size = scopes_size ( t, type );

	return !( size == 1 || size == 2 || size == 4 || size == 8 ) || initialize_copy_nontrivial ( t, type );

}

int32_t code::calls_reference_preference ( translation& t, int32_t a, int32_t b, const stock::list < operand >& arguments ) {

	const type_entry first = types_at ( t.types, t.functions [ a ].type );
	const type_entry second = types_at ( t.types, t.functions [ b ].type );
	int32_t better = 0;
	int32_t worse = 0;

	for ( int32_t i = 0; i < arguments.count ( ) && i < first.count && i < second.count; i++ ) {

		type_kind x = types_kind ( t.types, t.types.lists [ first.first + i ] );
		type_kind y = types_kind ( t.types, t.types.lists [ second.first + i ] );

		if ( x == y || ( x != type_kind::RVALUE && x != type_kind::REFERENCE ) || ( y != type_kind::RVALUE && y != type_kind::REFERENCE ) )
			continue;

		bool rvalue = !arguments [ i ].lvalue;

		if ( ( x == type_kind::RVALUE ) == rvalue )
			better++;
		else
			worse++;

	}

	return better > 0 && worse == 0 ? 1 : worse > 0 && better == 0 ? -1 : 0;

}

int32_t code::calls_converting_rank ( translation& t, const operand& value, int32_t record_type ) {

	int32_t found = initialize_constructors ( t, record_type );

	if ( found < 0 || value.kind == operand_kind::OVERLOADS || value.kind == operand_kind::BRACED || types_is_record ( t.types, value.type ) )
		return CONVERT_NONE;

	int32_t name = t.symbols [ found ].name;

	for ( int32_t walk = found; walk >= 0; walk = t.symbols [ walk ].next ) {

		const symbol& one = t.symbols [ walk ];

		if ( one.name != name || one.kind != symbol_kind::FUNCTION )
			continue;

		const function& made = t.functions [ one.entity ];
		const type_entry& shape = types_at ( t.types, made.type );

		if ( ( made.flags & FUNCTION_EXPLICIT ) || shape.count < 1 )
			continue;

		bool rest = true;

		for ( int32_t i = 1; i < shape.count; i++ )
			rest = rest && i < made.defaults_first.count ( ) && made.defaults_first [ i ] >= 0;

		int32_t parameter = t.types.lists [ shape.first ];
		int32_t stripped = types_is_reference ( t.types, parameter ) ? types_at ( t.types, parameter ).base : parameter;
		int32_t rank = types_is_record ( t.types, stripped ) ? CONVERT_NONE : types_is_reference ( t.types, parameter ) ? calls_reference_rank ( t, value, parameter ) : convert_rank ( t, value, parameter );

		if ( rest && rank >= 0 )
			return CONVERT_USER;

	}

	return CONVERT_NONE;

}

int32_t code::calls_reference_rank ( translation& t, const operand& value, int32_t type ) {

	const type_entry& reference = types_at ( t.types, type );
	int32_t referred = reference.base;
	bool referred_const = types_is_const ( t.types, referred );
	bool same = convert_same_unqualified ( t, value.type, referred );

	if ( value.kind == operand_kind::OVERLOADS )
		return CONVERT_NONE;

	int64_t offset = 0;

	if ( !same && value.kind == operand_kind::ADDRESS && convert_base_offset ( t, value.type, referred, false, offset ) ) {

		if ( reference.kind == type_kind::REFERENCE && !referred_const && !value.lvalue )
			return CONVERT_NONE;

		if ( types_is_const ( t.types, value.type ) && !referred_const )
			return CONVERT_NONE;

		return CONVERT_STANDARD;

	}

	if ( reference.kind == type_kind::REFERENCE ) {

		if ( same && value.kind == operand_kind::ADDRESS && value.lvalue )
			return types_is_const ( t.types, value.type ) && !referred_const ? CONVERT_NONE : CONVERT_EXACT;

		if ( !referred_const )
			return CONVERT_NONE;

		if ( same )
			return CONVERT_EXACT;

		return types_is_record ( t.types, referred ) ? calls_converting_rank ( t, value, referred ) : convert_rank ( t, value, referred );

	}

	if ( same && value.kind == operand_kind::ADDRESS && value.lvalue )
		return CONVERT_NONE;

	if ( same )
		return CONVERT_EXACT;

	return types_is_record ( t.types, referred ) ? CONVERT_NONE : convert_rank ( t, value, referred );

}

bool code::calls_viable ( translation& t, int32_t function_index, const operand& callee, stock::list < operand >& arguments, stock::list < int32_t >& ranks ) {

	const function& one = t.functions [ function_index ];
	const type_entry& type = types_at ( t.types, one.type );

	ranks.clear ( );

	if ( one.flags & FUNCTION_DELETED )
		return false;

	if ( t.converting && ( one.flags & FUNCTION_EXPLICIT ) )
		return false;

	if ( arguments.count ( ) > type.count )
		return false;

	for ( int32_t i = arguments.count ( ); i < type.count; i++ )
		if ( i >= one.defaults_first.count ( ) || one.defaults_first [ i ] < 0 )
			return false;

	if ( calls_is_member ( t, function_index ) && callee.object >= 0 && types_is_const ( t.types, callee.object_type ) && ( one.flags & FUNCTION_CONST ) == 0 )
		return false;

	for ( int32_t i = 0; i < arguments.count ( ); i++ ) {

		int32_t parameter = t.types.lists [ type.first + i ];

		if ( arguments [ i ].kind == operand_kind::BRACED ) {

			int32_t rank = calls_braced_rank ( t, arguments [ i ], parameter );

			if ( rank < 0 )
				return false;

			ranks.push ( rank );

			continue;

		}

		int64_t offset = 0;
		int32_t rank = types_is_reference ( t.types, parameter ) ? calls_reference_rank ( t, arguments [ i ], parameter ) : types_is_record ( t.types, parameter ) ? ( convert_same_unqualified ( t, arguments [ i ].type, parameter ) ? CONVERT_EXACT : convert_base_offset ( t, arguments [ i ].type, parameter, false, offset ) ? CONVERT_STANDARD : calls_converting_rank ( t, arguments [ i ], parameter ) ) : convert_rank ( t, arguments [ i ], parameter );

		if ( rank < 0 )
			return false;

		ranks.push ( rank );

	}

	return true;

}

int32_t code::calls_resolve ( translation& t, const operand& callee, stock::list < operand >& arguments, int32_t place ) {

	int32_t best = -1;
	bool best_template = false;
	bool ambiguous = false;
	stock::list < int32_t > best_ranks;
	stock::list < int32_t > ranks;
	int32_t name = t.symbols [ callee.symbol ].name;
	bool explicit_given = callee.explicit_count >= 0;
	int32_t considered = 0;

	for ( int32_t walk = callee.symbol; walk >= 0; walk = t.symbols [ walk ].next ) {

		const symbol one = t.symbols [ walk ];

		if ( one.name != name || ( one.kind != symbol_kind::FUNCTION && one.kind != symbol_kind::TEMPLATE ) )
			continue;

		int32_t candidate = -1;
		bool from_template = one.kind == symbol_kind::TEMPLATE;

		if ( !from_template ) {

			if ( explicit_given )
				continue;

			candidate = one.entity;

		} else {

			if ( !t.templates [ one.entity ].is_function )
				continue;

			int32_t failures = t.quiet_failures;

			t.quiet++;
			candidate = templates_function ( t, one.entity, explicit_given ? t.types.arguments.data ( ) + callee.explicit_first : nullptr, explicit_given ? callee.explicit_count : 0, arguments.data ( ), arguments.count ( ), place );
			t.quiet--;

			bool fine = t.quiet_failures == failures;

			t.quiet_failures = failures;

			if ( !fine || candidate < 0 )
				continue;

		}

		considered++;

		if ( !calls_viable ( t, candidate, callee, arguments, ranks ) || candidate == best )
			continue;

		if ( best < 0 ) {

			best = candidate;
			best_ranks = ranks;
			best_template = from_template;

			continue;

		}

		bool better = false;
		bool worse = false;

		for ( int32_t i = 0; i < ranks.count ( ); i++ ) {

			if ( ranks [ i ] < best_ranks [ i ] )
				better = true;
			else if ( ranks [ i ] > best_ranks [ i ] )
				worse = true;

		}

		if ( better && !worse ) {

			best = candidate;
			best_ranks = ranks;
			best_template = from_template;
			ambiguous = false;

		} else if ( !better && !worse && calls_reference_preference ( t, candidate, best, arguments ) != 0 ) {

			if ( calls_reference_preference ( t, candidate, best, arguments ) > 0 ) {

				best = candidate;
				best_ranks = ranks;
				best_template = from_template;
				ambiguous = false;

			}

		} else if ( !better && !worse ) {

			if ( best_template && !from_template ) {

				best = candidate;
				best_ranks = ranks;
				best_template = false;
				ambiguous = false;

			} else if ( best_template == from_template ) {

				ambiguous = true;

			}

		}

	}

	if ( best >= 0 && !ambiguous )
		return best;

	stock::writer message;
	stock::writer called;

	if ( names_letters ( t.names, name ) [ 0 ] == '(' ) {

		called.add ( stock::equal ( names_letters ( t.names, name ), DECLARATIONS_CONSTRUCTOR ) ? "constructor of " : "destructor of " );
		scopes_write_name ( t, t.symbols [ callee.symbol ].scope, called );

	} else {

		called.add ( names_letters ( t.names, name ) );

	}

	if ( ambiguous ) {

		message.add ( "the call to " ).add ( called.get ( ), called.size ( ) ).add ( " is ambiguous" );

	} else {

		message.add ( "no " ).add ( called.get ( ), called.size ( ) ).add ( considered > 0 ? " takes these arguments: (" : " can be called here: (" );

		for ( int32_t i = 0; i < arguments.count ( ); i++ ) {

			if ( i > 0 )
				message.add ( ", " );

			if ( arguments [ i ].kind == operand_kind::OVERLOADS )
				message.add ( "a function" );
			else if ( arguments [ i ].kind == operand_kind::BRACED )
				message.add ( "a braced list" );
			else
				scopes_write_type ( t, arguments [ i ].type, message );

		}

		message.add ( ")" );

	}

	read_problem ( t, place, message );

	return -1;

}

code::operand code::calls_default ( translation& t, int32_t function_index, int32_t index, int32_t place ) {

	const function& one = t.functions [ function_index ];
	int32_t first = one.defaults_first [ index ];
	int32_t end = one.defaults_end [ index ];
	stock::list < pack_index > packs;
	int32_t at = 0;
	int32_t current = 0;
	bool pattern = false;
	bool angle = false;
	int32_t split = -1;
	bool discard = false;

	templates_save ( t, packs, at, current, pattern, angle, split, discard );
	t.discard = discard;
	t.current = one.context;
	t.at = first;

	operand value = expressions_assignment ( t );

	if ( t.at != end && !expressions_is_bad ( value ) )
		read_problem ( t, first, "this default argument does not end where expected" );

	templates_restore ( t, packs, at, current, pattern, angle, split, discard );

	return value;

}

bool code::calls_memory_result ( translation& t, int32_t result_type, bool member ) {

	if ( !types_is_record ( t.types, result_type ) )
		return false;

	return member || !scopes_trivial_return ( t, result_type );

}

code::ir_type code::calls_abi_type ( translation& t, int32_t type ) {

	if ( types_is_reference ( t.types, type ) )
		return ir_type::I64;

	if ( types_is_record ( t.types, type ) ) {

		int64_t size = calls_by_address ( t, type ) ? 0 : scopes_size ( t, type );

		switch ( size ) {

			case 1: return ir_type::I8;
			case 2: return ir_type::I16;
			case 4: return ir_type::I32;
			case 8: return ir_type::I64;
			default: return ir_type::I64;

		}

	}

	return lower_type ( t, type );

}

code::ir_type code::calls_result_type ( translation& t, int32_t result_type, bool member ) {

	if ( types_kind ( t.types, result_type ) == type_kind::VOID )
		return ir_type::NONE;

	if ( calls_memory_result ( t, result_type, member ) )
		return ir_type::I64;

	return calls_abi_type ( t, result_type );

}

int32_t code::calls_braced_rank ( translation& t, const operand& value, int32_t parameter ) {

	int32_t target = parameter;

	if ( types_is_reference ( t.types, parameter ) ) {

		target = types_at ( t.types, parameter ).base;

		if ( types_kind ( t.types, parameter ) == type_kind::REFERENCE && !types_is_const ( t.types, target ) )
			return CONVERT_NONE;

	}

	const type_entry& plain = types_at ( t.types, types_unqualified ( t.types, target ) );

	if ( plain.kind == type_kind::RECORD || plain.kind == type_kind::ARRAY )
		return CONVERT_USER;

	int32_t open = static_cast < int32_t > ( value.number );
	int32_t close = read_close_of ( t, open );

	if ( close == open + 1 )
		return CONVERT_EXACT;

	for ( int32_t at = open + 1; at < close; at++ ) {

		if ( piece_mark ( t.tokens [ at ], "," ) && at + 1 < close )
			return CONVERT_NONE;

		if ( piece_mark ( t.tokens [ at ], "(" ) || piece_mark ( t.tokens [ at ], "[" ) || piece_mark ( t.tokens [ at ], "{" ) )
			at = read_close_of ( t, at );

	}

	return CONVERT_STANDARD;

}

code::operand code::calls_braced ( translation& t, const operand& value, int32_t type, int32_t place ) {

	int32_t plain = types_unqualified ( t.types, type );

	if ( !scopes_complete ( t, plain, place ) )
		return expressions_bad ( );

	int64_t size = scopes_size ( t, plain );
	int32_t back = t.at;
	init_place at;
	operand made;

	at.address = lower_slot ( t, size > 0 ? size : 1, scopes_align ( t, plain ) );
	t.at = static_cast < int32_t > ( value.number );
	initialize_braced ( t, at, plain, place );
	t.at = back;
	cleanup_temporary ( t, at.address, plain );
	made.kind = operand_kind::ADDRESS;
	made.type = plain;
	made.value = at.address;
	made.place = place;

	return made;

}

int32_t code::calls_pass ( translation& t, const operand& given, int32_t type, int32_t place ) {

	operand value = given;

	if ( given.kind == operand_kind::BRACED ) {

		value = calls_braced ( t, given, types_is_reference ( t.types, type ) ? types_at ( t.types, type ).base : type, place );

		if ( expressions_is_bad ( value ) )
			return -1;

		if ( !types_is_record ( t.types, value.type ) && types_kind ( t.types, value.type ) != type_kind::ARRAY && !types_is_reference ( t.types, type ) )
			value = convert_value ( t, value );

	}

	int32_t wanted = types_is_reference ( t.types, type ) ? types_at ( t.types, type ).base : type;
	int64_t slice = 0;

	if ( !types_is_reference ( t.types, type ) && types_is_record ( t.types, wanted ) && value.kind == operand_kind::ADDRESS && convert_base_offset ( t, value.type, wanted, false, slice ) ) {

		value.value = convert_base_address ( t, value.value, value.type, wanted );
		value.type = types_qualified ( t.types, types_unqualified ( t.types, wanted ), types_at ( t.types, value.type ).qualifiers );
		value.lvalue = true;

	}

	if ( types_is_record ( t.types, wanted ) && !convert_same_unqualified ( t, value.type, wanted ) && initialize_constructors ( t, wanted ) >= 0 ) {

		operand made = expressions_temporary ( t, types_unqualified ( t.types, wanted ), place );
		stock::list < operand > arguments;

		arguments.push ( value );

		if ( expressions_is_bad ( made ) || !initialize_construct ( t, made.value, made.type, arguments, true, place ) )
			return -1;

		value = made;

	}

	if ( types_is_reference ( t.types, type ) ) {

		int32_t referred = types_at ( t.types, type ).base;
		int64_t offset = 0;

		if ( value.kind == operand_kind::ADDRESS && convert_same_unqualified ( t, value.type, referred ) )
			return value.value;

		if ( value.kind == operand_kind::ADDRESS && convert_base_offset ( t, value.type, referred, false, offset ) )
			return convert_base_address ( t, value.value, value.type, referred );

		if ( types_is_record ( t.types, referred ) ) {

			read_problem ( t, place, "this value cannot bind to the reference" );

			return -1;

		}

		operand converted = convert_to ( t, value, referred, place, false );
		int64_t size = scopes_size ( t, referred );
		int32_t slot = lower_slot ( t, size > 0 ? size : 8, scopes_align ( t, referred ) );

		lower_store ( t, slot, convert_materialize ( t, converted ) );

		return slot;

	}

	if ( types_is_record ( t.types, type ) ) {

		if ( !convert_same_unqualified ( t, value.type, type ) ) {

			read_problem ( t, place, "this value cannot be passed as that class" );

			return -1;

		}

		operand source = convert_address ( t, value );
		int64_t size = scopes_size ( t, type );
		ir_type abi = calls_abi_type ( t, type );

		if ( !calls_by_address ( t, type ) ) {

			if ( !value.lvalue )
				cleanup_release ( t, source.value );

			return lower_load ( t, abi, source.value );

		}

		int32_t copy = lower_slot ( t, size, scopes_align ( t, type ) );

		initialize_copy ( t, copy, value, type, place );

		return copy;

	}

	operand converted = convert_to ( t, value, type, place, false );

	return convert_materialize ( t, converted );

}

code::operand code::calls_emit ( translation& t, int32_t function_type, bool member, int32_t this_value, int32_t callee_value, int32_t symbol, stock::list < operand >& arguments, int32_t hidden, int32_t place ) {

	const type_entry type = types_at ( t.types, function_type );
	int32_t result = type.base;
	bool memory = calls_memory_result ( t, result, member );
	stock::list < int32_t > values;
	int32_t sret = -1;

	if ( types_is_record ( t.types, result ) && !scopes_complete ( t, result, place ) )
		return expressions_bad ( );

	if ( member )
		values.push ( this_value );

	if ( hidden >= 0 && type.variadic )
		values.push ( hidden );

	if ( memory ) {

		sret = lower_slot ( t, scopes_size ( t, result ), scopes_align ( t, result ) );
		values.push ( sret );

	}

	for ( int32_t i = 0; i < arguments.count ( ) && i < type.count; i++ )
		values.push ( calls_pass ( t, arguments [ i ], t.types.lists [ type.first + i ], place ) );

	if ( hidden >= 0 && !type.variadic )
		values.push ( hidden );

	ir_type result_ir = calls_result_type ( t, result, member );
	int32_t call = lower_call ( t, result_ir, callee_value, callee_value >= 0 ? -1 : symbol, values.data ( ), values.count ( ) );
	operand made;

	made.place = place;
	made.type = types_referred ( t.types, result );

	if ( types_kind ( t.types, result ) == type_kind::VOID )
		return made;

	if ( types_is_reference ( t.types, result ) ) {

		made.kind = operand_kind::ADDRESS;
		made.lvalue = types_kind ( t.types, result ) == type_kind::REFERENCE;
		made.value = call;

		return made;

	}

	if ( memory ) {

		made.kind = operand_kind::ADDRESS;
		made.type = types_unqualified ( t.types, result );
		made.value = sret;
		cleanup_temporary ( t, made.value, made.type );

		return made;

	}

	if ( types_is_record ( t.types, result ) ) {

		made.kind = operand_kind::ADDRESS;
		made.type = types_unqualified ( t.types, result );
		made.value = lower_slot ( t, scopes_size ( t, result ), scopes_align ( t, result ) );
		lower_store ( t, made.value, call );
		cleanup_temporary ( t, made.value, made.type );

		return made;

	}

	made.kind = operand_kind::VALUE;
	made.type = types_unqualified ( t.types, result );
	made.value = call;

	return made;

}

int32_t code::calls_vtable ( translation& t, int32_t record_index ) {

	if ( t.records [ record_index ].vtable >= 0 )
		return t.records [ record_index ].vtable;

	stock::writer name;
	stock::writer shown;

	scopes_write_type ( t, t.records [ record_index ].type, shown );
	shown.add ( "::(vtable)" );
	mangle_table ( t, record_index, t.records [ record_index ].vfptr, "??_7", '6', name );

	int32_t symbol = ir_symbol_find ( t.module, name.get ( ), name.size ( ) );

	if ( symbol < 0 ) {

		symbol = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::READ_ONLY );
		t.module.symbols [ symbol ].shown = stock::text ( shown.get ( ), shown.size ( ) );

	}

	stock::list < int32_t > slots = t.records [ record_index ].slots;
	bool internal = scopes_internal ( t, t.records [ record_index ].scope );

	t.records [ record_index ].vtable = symbol;
	t.module.symbols [ symbol ].defined = true;
	t.module.symbols [ symbol ].shared = !internal;
	t.module.symbols [ symbol ].local = internal;
	t.module.symbols [ symbol ].align = 8;
	t.module.symbols [ symbol ].head = 8;
	t.module.symbols [ symbol ].size = slots.count ( ) * 8 + 8;
	t.module.symbols [ symbol ].bytes.fill ( slots.count ( ) * 8 + 8, 0 );

	ir_relocation located;

	located.symbol = rtti_locator ( t, record_index, -1 );
	t.module.symbols [ symbol ].relocations.push ( located );

	for ( int32_t s = 0; s < slots.count ( ); s++ ) {

		if ( t.functions [ slots [ s ] ].flags & FUNCTION_PURE )
			continue;

		ir_relocation moved;

		moved.offset = s * 8 + 8;
		moved.symbol = calls_symbol ( t, ( t.functions [ slots [ s ] ].flags & FUNCTION_DESTRUCTOR ) ? dynamic_deleting ( t, record_index ) : slots [ s ] );
		t.module.symbols [ symbol ].relocations.push ( moved );

	}

	return symbol;

}

void code::calls_store_vfptr ( translation& t, int32_t address, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	if ( one.kind != type_kind::RECORD || one.entity < 0 || address < 0 || !lower_live ( t ) )
		return;

	int32_t record_index = one.entity;

	if ( t.records [ record_index ].vfptr != ENTITIES_NO_VFPTR )
		lower_store ( t, lower_offset ( t, address, t.records [ record_index ].vfptr ), lower_symbol ( t, calls_vtable ( t, record_index ) ) );

	for ( int32_t k = 0; k < t.records [ record_index ].table_offsets.count ( ); k++ )
		lower_store ( t, calls_table_address ( t, address, record_index, k ), lower_symbol ( t, dynamic_secondary_vtable ( t, record_index, k ) ) );

}

int32_t code::calls_table_address ( translation& t, int32_t address, int32_t record_index, int32_t k ) {

	if ( k < 0 )
		return lower_offset ( t, address, t.records [ record_index ].vfptr );

	int32_t vbase = t.records [ record_index ].table_vbases [ k ];
	int64_t offset = t.records [ record_index ].table_offsets [ k ];

	if ( vbase < 0 )
		return lower_offset ( t, address, offset );

	return lower_offset ( t, bases_vbase_address ( t, address, record_index, vbase ), offset - bases_vbase_offset ( t, record_index, vbase ) );

}

int64_t code::calls_this_offset ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	if ( one.this_table < 0 || one.record < 0 )
		return 0;

	return t.records [ one.record ].table_offsets [ one.this_table ];

}

bool code::calls_has_vbases ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	return ( one.flags & FUNCTION_CONSTRUCTOR ) && one.record >= 0 && !t.records [ one.record ].vbases.empty ( );

}

code::operand code::calls_function ( translation& t, int32_t function_index, int32_t object, int32_t object_type, stock::list < operand >& arguments, int32_t place ) {

	bool direct = t.direct;
	bool part = t.part_next;
	int32_t flag = t.flag_next;

	t.direct = false;
	t.part_next = false;
	t.flag_next = -1;

	if ( t.functions [ function_index ].flags & FUNCTION_DELETED ) {

		read_problem ( t, place, "this function is deleted" );

		return expressions_bad ( );

	}

	bool member = calls_is_member ( t, function_index );

	if ( member && object < 0 && lower_live ( t ) ) {

		stock::writer message;

		message.add ( names_letters ( t.names, t.functions [ function_index ].name ) ).add ( " is a member function and needs an object" );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	int32_t type = t.functions [ function_index ].type;
	int32_t wanted = types_at ( t.types, type ).count;

	for ( int32_t i = arguments.count ( ); i < wanted; i++ ) {

		operand value = calls_default ( t, function_index, i, place );

		if ( expressions_is_bad ( value ) )
			return value;

		arguments.push ( value );

	}

	operand folded;

	if ( ( t.functions [ function_index ].flags & FUNCTION_CONSTEXPR ) && !member && constants_call ( t, function_index, arguments, place, folded ) )
		return folded;

	if ( member && arguments.count ( ) == 1 && comparisons_is_defaulted_equal ( t, function_index ) ) {

		operand other = convert_address ( t, arguments [ 0 ] );

		if ( expressions_is_bad ( other ) )
			return other;

		return comparisons_default_equal ( t, t.functions [ function_index ].record, object, other.value, place );

	}

	int32_t symbol = calls_symbol ( t, function_index );
	int32_t owner = t.functions [ function_index ].record;
	const type_entry& holder = types_at ( t.types, object_type );

	if ( member && owner >= 0 && holder.kind == type_kind::RECORD && holder.entity >= 0 && holder.entity != owner && scopes_is_base ( t, holder.entity, owner ) && lower_live ( t ) )
		object = bases_address ( t, object, holder.entity, owner );

	int32_t slot = owner >= 0 ? t.records [ owner ].slots.find ( function_index ) : -1;
	int32_t hidden = -1;

	if ( calls_has_vbases ( t, function_index ) && lower_live ( t ) )
		hidden = flag >= 0 ? flag : lower_constant ( t, ir_type::I32, part ? 0 : 1 );

	if ( member && !direct && slot >= 0 && ( t.functions [ function_index ].flags & FUNCTION_VIRTUAL ) ) {

		int32_t table = lower_load ( t, ir_type::I64, lower_offset ( t, object, t.records [ owner ].vfptr ) );
		int32_t target = lower_load ( t, ir_type::I64, lower_offset ( t, table, static_cast < int64_t > ( slot ) * 8 ) );

		if ( t.functions [ function_index ].flags & FUNCTION_DESTRUCTOR ) {

			int32_t values [ 2 ] = { object, lower_constant ( t, ir_type::I32, 0 ) };
			operand made;

			lower_call ( t, ir_type::I64, target, -1, values, 2 );
			made.type = types_builtin ( type_kind::VOID );
			made.place = place;

			return made;

		}

		return calls_emit ( t, type, member, object, target, -1, arguments, -1, place );

	}

	if ( member && !direct && slot < 0 && owner >= 0 && ( t.functions [ function_index ].flags & FUNCTION_VIRTUAL ) && lower_live ( t ) ) {

		for ( int32_t k = 0; k < t.records [ owner ].table_offsets.count ( ); k++ ) {

			int32_t first = t.records [ owner ].table_firsts [ k ];
			int32_t end = scopes_table_end ( t.records [ owner ], k );

			for ( int32_t e = first; e < end; e++ ) {

				if ( t.records [ owner ].table_slots [ e ] != function_index )
					continue;

				int32_t moved = calls_table_address ( t, object, owner, k );
				int32_t table = lower_load ( t, ir_type::I64, moved );
				int32_t target = lower_load ( t, ir_type::I64, lower_offset ( t, table, static_cast < int64_t > ( e - first ) * 8 ) );

				return calls_emit ( t, type, member, moved, target, -1, arguments, -1, place );

			}

		}

	}

	if ( member && owner >= 0 && t.functions [ function_index ].this_table >= 0 && lower_live ( t ) )
		object = calls_table_address ( t, object, owner, t.functions [ function_index ].this_table );

	return calls_emit ( t, type, member, object, -1, symbol, arguments, hidden, place );

}

code::operand code::calls_indirect ( translation& t, const operand& pointer, stock::list < operand >& arguments, int32_t place ) {

	int32_t function_type = types_at ( t.types, pointer.type ).base;
	const type_entry type = types_at ( t.types, function_type );

	if ( arguments.count ( ) != type.count ) {

		stock::writer message;

		message.add ( "this function pointer takes " ).number ( type.count ).add ( " arguments but " ).number ( arguments.count ( ) ).add ( " were given" );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	int32_t callee = convert_materialize ( t, pointer );

	return calls_emit ( t, function_type, false, -1, callee, -1, arguments, -1, place );

}

code::operand code::calls_invoke ( translation& t, const operand& callee, stock::list < operand >& arguments, int32_t place ) {

	for ( const operand& one : arguments )
		if ( expressions_is_bad ( one ) )
			return expressions_bad ( );

	if ( callee.kind == operand_kind::OVERLOADS ) {

		int32_t chosen = calls_resolve ( t, callee, arguments, place );

		if ( chosen < 0 )
			return expressions_bad ( );

		int32_t object = callee.object;
		int32_t object_type = callee.object_type;

		int32_t this_value = -1;
		int32_t this_type = 0;

		if ( calls_is_member ( t, chosen ) && object < 0 && t.emit >= 0 && t.emissions [ t.emit ].closure_record != t.functions [ chosen ].record && expressions_current_this ( t, place, this_value, this_type ) ) {

			int32_t record_type = types_at ( t.types, this_type ).base;
			int32_t here = types_at ( t.types, types_unqualified ( t.types, record_type ) ).entity;

			if ( here == t.functions [ chosen ].record || ( here >= 0 && t.functions [ chosen ].record >= 0 && scopes_is_base ( t, here, t.functions [ chosen ].record ) ) ) {

				object = this_value;
				object_type = record_type;

			}

		}

		t.direct = callee.condition;

		return calls_function ( t, chosen, object, object_type, arguments, place );

	}

	if ( callee.kind == operand_kind::ADDRESS && types_is_record ( t.types, callee.type ) ) {

		int32_t record_index = types_at ( t.types, types_unqualified ( t.types, callee.type ) ).entity;

		if ( t.records [ record_index ].generic >= 0 )
			return closures_call ( t, callee, arguments, place );

		int32_t found = scopes_find_here ( t, t.records [ record_index ].members, names_intern ( t.names, "operator()" ) );

		if ( found < 0 ) {

			read_problem ( t, place, "this object cannot be called" );

			return expressions_bad ( );

		}

		operand member;

		member.kind = operand_kind::OVERLOADS;
		member.symbol = found;
		member.object = callee.value;
		member.object_type = callee.type;
		member.type = types_builtin ( type_kind::VOID );

		return calls_invoke ( t, member, arguments, place );

	}

	operand value = convert_value ( t, callee );

	if ( types_is_pointer ( t.types, value.type ) && types_kind ( t.types, types_at ( t.types, value.type ).base ) == type_kind::FUNCTION )
		return calls_indirect ( t, value, arguments, place );

	if ( !expressions_is_bad ( callee ) )
		read_problem ( t, place, "this is not a function" );

	return expressions_bad ( );

}

void code::calls_mangle ( translation& t, int32_t function_index, stock::writer& out ) {

	const function& one = t.functions [ function_index ];

	if ( ( ( one.flags & FUNCTION_EXTERN_C ) && one.record < 0 ) || ( one.record < 0 && one.scope == ENTITIES_GLOBAL_SCOPE && stock::equal ( names_letters ( t.names, one.name ), "main" ) ) ) {

		out.add ( names_letters ( t.names, one.name ) );

		return;

	}

	int32_t owner = one.record >= 0 ? t.records [ one.record ].members : one.scope;

	if ( owner > 0 ) {

		stock::writer qualified;

		scopes_write_name ( t, owner, qualified );

		if ( !qualified.empty ( ) )
			out.add ( qualified.get ( ), qualified.size ( ) ).add ( "::" );

	}

	out.add ( names_letters ( t.names, one.name ) );

	if ( one.template_index >= 0 ) {

		out.letter ( '<' );
		scopes_write_arguments ( t, t.types.arguments.data ( ) + one.arguments_first, one.arguments_count, out );
		out.letter ( '>' );

	}

	const type_entry type = types_at ( t.types, one.type );

	out.letter ( '(' );

	for ( int32_t i = 0; i < type.count; i++ ) {

		if ( i > 0 )
			out.letter ( ',' );

		scopes_write_type ( t, t.types.lists [ type.first + i ], out );

	}

	out.letter ( ')' );

	if ( one.flags & FUNCTION_CONST )
		out.add ( " const" );

}

void code::calls_link_name ( translation& t, int32_t function_index, stock::writer& out ) {

	const function& one = t.functions [ function_index ];

	if ( mangle_plain ( t, function_index ) ) {

		out.add ( names_letters ( t.names, one.name ) );

		return;

	}

	if ( ( one.flags & ( FUNCTION_INTERNAL | FUNCTION_LAMBDA ) ) || one.made == function_made::STATIC_DESTROY ) {

		calls_mangle ( t, function_index, out );

		return;

	}

	if ( one.made == function_made::THUNK ) {

		mangle_thunk ( t, one.target, one.adjust, out );

		return;

	}

	mangle_function ( t, function_index, out );

}

int32_t code::calls_symbol ( translation& t, int32_t function_index ) {

	if ( t.functions [ function_index ].symbol >= 0 ) {

		if ( !t.soft )
			t.module.symbols [ t.functions [ function_index ].symbol ].firm = true;

		return t.functions [ function_index ].symbol;

	}

	stock::writer name;
	stock::writer shown;

	calls_mangle ( t, function_index, shown );
	calls_link_name ( t, function_index, name );

	const function& one = t.functions [ function_index ];
	int32_t symbol = ( one.flags & ( FUNCTION_INTERNAL | FUNCTION_LAMBDA ) ) ? -1 : ir_symbol_find ( t.module, name.get ( ), name.size ( ) );

	if ( symbol < 0 ) {

		if ( one.flags & ( FUNCTION_INTERNAL | FUNCTION_LAMBDA ) ) {

			name.add ( "@" ).number ( t.strings );
			shown.add ( "@" ).number ( t.strings++ );

		}

		symbol = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::FUNCTION );
		t.module.symbols [ symbol ].shown = stock::text ( shown.get ( ), shown.size ( ) );

	}

	while ( t.symbol_functions.count ( ) <= symbol )
		t.symbol_functions.push ( -1 );

	t.symbol_functions [ symbol ] = function_index;

	ir_symbol& made = t.module.symbols [ symbol ];

	made.local = ( one.flags & ( FUNCTION_INTERNAL | FUNCTION_LAMBDA ) ) != 0;
	made.shared = ( one.flags & FUNCTION_INLINE ) != 0 && !made.local;
	made.firm = made.firm || !t.soft;
	made.exported = ( one.flags & FUNCTION_EXPORT ) != 0;
	made.file = t.tokens [ one.place ].file;
	made.line = t.tokens [ one.place ].line;
	t.functions [ function_index ].symbol = symbol;

	if ( t.functions [ function_index ].body_first >= 0 || t.functions [ function_index ].made != function_made::WRITTEN )
		calls_request ( t, function_index );

	return symbol;

}

void code::calls_request ( translation& t, int32_t function_index ) {

	function& one = t.functions [ function_index ];

	if ( one.requested || ( one.body_first < 0 && one.made == function_made::WRITTEN ) || ( one.flags & FUNCTION_LAMBDA ) )
		return;

	one.requested = true;
	t.queue.push ( function_index );

}

int32_t code::calls_pick_for_type ( translation& t, const operand& overloads, int32_t function_type, int32_t place ) {

	int32_t name = t.symbols [ overloads.symbol ].name;

	for ( int32_t walk = overloads.symbol; walk >= 0; walk = t.symbols [ walk ].next ) {

		const symbol& one = t.symbols [ walk ];

		if ( one.name == name && one.kind == symbol_kind::FUNCTION && t.functions [ one.entity ].type == function_type && !calls_is_member ( t, one.entity ) ) {

			calls_symbol ( t, one.entity );

			return one.entity;

		}

	}

	stock::writer message;

	message.add ( "no " ).add ( names_letters ( t.names, name ) ).add ( " has the type " );
	scopes_write_type ( t, function_type, message );
	read_problem ( t, place, message );

	return -1;

}

bool code::calls_overload_matches ( translation& t, const operand& overloads, int32_t function_type ) {

	int32_t name = t.symbols [ overloads.symbol ].name;

	for ( int32_t walk = overloads.symbol; walk >= 0; walk = t.symbols [ walk ].next ) {

		const symbol& one = t.symbols [ walk ];

		if ( one.name == name && one.kind == symbol_kind::FUNCTION && t.functions [ one.entity ].type == function_type && !calls_is_member ( t, one.entity ) )
			return true;

	}

	return false;

}