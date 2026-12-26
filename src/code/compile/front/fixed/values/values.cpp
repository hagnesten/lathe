#include "code/compile/front/fixed/values/values.h"
#include "code/compile/front/long_doubles/long_doubles.h"
#include "code/compile/front/aggregates/aggregates.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/conditional/conditional.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/fixed/names/names.h"
#include "code/compile/front/guides/guides.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/member_pointers/member_pointers.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/system_names/linked/linked.h"
#include "stock/memory/bytes/bytes.h"

bool code::fixed_values_scalar ( const translation& t, int32_t type ) {

	return types_kind ( t.types, type ) != type_kind::RECORD;

}

int32_t code::fixed_values_keep ( translation& t, fixed_value& made ) {

	uint64_t key = 1469598103934665603ull;
	uint64_t parts [ 3 ] = { static_cast < uint64_t > ( made.type ), static_cast < uint64_t > ( made.global ), static_cast < uint64_t > ( made.number ^ made.high ) };

	for ( uint64_t part : parts )
		key = ( key ^ part ) * 1099511628211ull;

	for ( uint8_t byte : made.bytes )
		key = ( key ^ byte ) * 1099511628211ull;

	for ( ;; key++ ) {

		int32_t known = stock::lookup_find ( t.fixed_keys, key );

		if ( known < 0 )
			break;

		const fixed_value& other = t.fixed_values [ known ];
		bool same = other.type == made.type && other.global == made.global && other.number == made.number && other.high == made.high && other.bytes.count ( ) == made.bytes.count ( ) && other.relocations.count ( ) == made.relocations.count ( );

		same = same && stock::bytes_equal ( other.bytes.data ( ), made.bytes.data ( ), made.bytes.count ( ) );

		for ( int32_t i = 0; same && i < made.relocations.count ( ); i++ )
			same = other.relocations [ i ].offset == made.relocations [ i ].offset && other.relocations [ i ].symbol == made.relocations [ i ].symbol && other.relocations [ i ].addend == made.relocations [ i ].addend;

		if ( same )
			return known;

	}

	stock::writer shown;
	int32_t index = t.fixed_values.count ( );

	fixed_names_write_value ( t, made, shown );
	made.shown = stock::text ( shown.get ( ), shown.size ( ) );
	stock::lookup_set ( t.fixed_keys, key, index );
	t.fixed_values.push ( stock::move ( made ) );

	return index;

}

int32_t code::fixed_values_hold ( translation& t, const operand& given ) {

	held_value& made = t.held_values.emplace ( );

	made.given = given;
	made.scope = t.current;

	return t.held_values.count ( ) - 1;

}

code::operand code::fixed_values_live ( translation& t, const operand& given ) {

	operand made = given;

	if ( made.kind == operand_kind::ADDRESS )
		made.value = lower_offset ( t, lower_symbol ( t, made.global ), made.number );

	return made;

}

int32_t code::fixed_values_symbol ( translation& t, int32_t index ) {

	if ( t.fixed_values [ index ].symbol >= 0 )
		return t.fixed_values [ index ].symbol;

	const fixed_value one = t.fixed_values [ index ];
	stock::writer name;
	bool local = fixed_values_internal ( t, index );

	if ( t.module.system == os::system_kind::LINUX )
		linked_object ( t, index, name );
	else
		fixed_names_object ( t, index, name );

	if ( local )
		name.add ( "@" ).number ( t.strings++ );

	int32_t symbol = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::READ_ONLY );
	ir_symbol& made = t.module.symbols [ symbol ];

	made.shown = one.shown;
	made.local = local;
	made.shared = !local;
	made.defined = true;
	made.size = one.bytes.count ( );
	made.align = scopes_align ( t, one.type );
	made.bytes = one.bytes;
	made.relocations = one.relocations;
	t.fixed_values [ index ].symbol = symbol;

	return symbol;

}

code::operand code::fixed_values_scalar_operand ( translation& t, const fixed_value& value, int32_t place ) {

	operand made;

	if ( types_is_reference ( t.types, value.type ) ) {

		made.kind = operand_kind::ADDRESS;
		made.lvalue = true;
		made.type = types_referred ( t.types, value.type );
		made.number = value.number;

	} else if ( longs_is ( t, value.type ) ) {

		made = longs_from_bits ( t, value.type, value.number, value.high );

	} else if ( types_is_floating ( t.types, value.type ) ) {

		double real = 0.0;

		stock::bytes_copy ( &real, &value.number, 8 );
		made = convert_real ( value.type, real );

	} else {

		made = convert_constant ( value.type, value.number );

	}

	made.global = value.global;
	made.place = place;

	return made;

}

code::operand code::fixed_values_operand ( translation& t, int32_t index, int32_t place ) {

	const fixed_value one = t.fixed_values [ index ];

	if ( fixed_values_scalar ( t, one.type ) )
		return fixed_values_live ( t, fixed_values_scalar_operand ( t, one, place ) );

	operand made;

	made.kind = operand_kind::ADDRESS;
	made.lvalue = true;
	made.type = types_qualified ( t.types, one.type, TYPES_CONST );
	made.global = fixed_values_symbol ( t, index );
	made.place = place;

	return fixed_values_live ( t, made );

}

bool code::fixed_values_finish ( translation& t, const constant_trial& trial, int32_t type, fixed_value& out ) {

	ir_symbol made;
	bool reference = types_is_reference ( t.types, type );

	made.size = reference ? 8 : scopes_size ( t, type );
	t.emissions [ t.emit ].cleanups.clear ( );

	if ( !constants_close ( t, trial, -1, made ) )
		return false;

	out.type = type;

	if ( !fixed_values_scalar ( t, type ) ) {

		out.bytes = stock::move ( made.bytes );
		out.relocations = stock::move ( made.relocations );

		return true;

	}

	if ( types_kind ( t.types, type ) == type_kind::MEMBER ) {

		int32_t aimed = made.relocations.empty ( ) ? -1 : made.relocations [ 0 ].symbol;

		member_pointers_read ( t, type, made.bytes.data ( ), aimed, out.number, out.global );

		return true;

	}

	stock::bytes_copy ( &out.number, made.bytes.data ( ), made.size < 8 ? made.size : 8 );

	if ( longs_is ( t, type ) )
		stock::bytes_copy ( &out.high, made.bytes.data ( ) + 8, 8 );

	if ( types_kind ( t.types, type ) == type_kind::FLOAT ) {

		float narrow = 0.0f;

		stock::bytes_copy ( &narrow, made.bytes.data ( ), 4 );

		double real = narrow;

		stock::bytes_copy ( &out.number, &real, 8 );

	} else if ( !made.relocations.empty ( ) ) {

		out.global = made.relocations [ 0 ].symbol;
		out.number = made.relocations [ 0 ].addend;

	} else if ( types_is_integer ( t.types, type ) || types_kind ( t.types, type ) == type_kind::ENUM ) {

		out.number = convert_wrap ( t, out.number, type );

	}

	return true;

}

bool code::fixed_values_address ( translation& t, int32_t start, operand& out ) {

	int32_t end = t.at;
	int32_t type = types_reference ( t.types, out.type );
	constant_trial trial;
	fixed_value made;

	t.at = start;
	constants_open ( t, start, trial );
	lower_store ( t, trial.address, convert_address ( t, expressions_conditional ( t ) ).value );

	bool fine = fixed_values_finish ( t, trial, type, made ) && made.global >= 0;

	t.at = end;

	if ( fine )
		out = fixed_values_scalar_operand ( t, made, start );

	return fine;

}

bool code::fixed_values_evaluate ( translation& t, int32_t start, int32_t type, fixed_value& out ) {

	int32_t end = t.at;
	constant_trial trial;
	init_place at;

	t.at = start;
	constants_open ( t, start, trial );
	at.address = trial.address;

	if ( !fixed_values_scalar ( t, type ) )
		initialize_zero ( t, at, type, scopes_size ( t, type ) );

	initialize_from ( t, at, type, expressions_conditional ( t ), start );

	bool fine = fixed_values_finish ( t, trial, type, out );

	t.at = end;

	return fine;

}

bool code::fixed_values_refuse ( translation& t, int32_t place ) {

	stock::writer message;

	message.add ( "this template argument is not a constant" );

	if ( !t.evaluated_why.empty ( ) )
		message.add ( ": it " ).add ( t.evaluated_why );

	read_problem ( t, place, message );

	return false;

}

bool code::fixed_values_read ( translation& t, template_argument& out ) {

	int32_t start = t.at;
	bool discard = t.discard;
	bool pattern = t.pattern;
	bool previewing = t.previewing;

	if ( read_mark ( t, "{" ) ) {

		out.kind = argument_kind::HELD;
		out.value = fixed_values_hold ( t, expressions_braced ( t ) );

		return true;

	}

	t.evaluated_why = stock::text ( );
	t.previewing = true;
	t.discard = true;
	t.pattern = false;

	operand seen = expressions_conditional ( t );
	int32_t type = types_unqualified ( t.types, seen.type );
	bool whole = types_is_integer ( t.types, type ) || types_kind ( t.types, type ) == type_kind::ENUM;
	bool settled = seen.kind == operand_kind::OVERLOADS || ( seen.kind == operand_kind::CONSTANT && !whole );
	bool number = whole && seen.kind == operand_kind::CONSTANT && seen.global < 0;
	fixed_value made;

	t.discard = discard;
	t.previewing = previewing;
	out.named = seen.kind == operand_kind::CONSTANT && seen.lvalue ? seen.named : -1;

	if ( !settled && !number && !expressions_is_bad ( seen ) ) {

		if ( seen.lvalue )
			settled = fixed_values_address ( t, start, seen );

		if ( !settled && fixed_values_evaluate ( t, start, type, made ) ) {

			number = whole;
			settled = !whole;
			seen = whole ? convert_constant ( type, made.number ) : seen;

		}

	}

	t.pattern = pattern;

	if ( expressions_is_bad ( seen ) )
		return false;

	if ( !settled && !number ) {

		if ( !whole )
			return fixed_values_refuse ( t, start );

		stock::writer message;

		message.add ( "expected an integer constant" );

		if ( !t.evaluated_why.empty ( ) )
			message.add ( "; evaluating the call " ).add ( t.evaluated_why );

		read_problem ( t, start, message );

		return false;

	}

	out.kind = number ? argument_kind::VALUE : argument_kind::HELD;
	out.type = number ? seen.type : 0;
	out.value = seen.number;

	if ( number )
		return true;

	if ( made.type != 0 && !fixed_values_scalar ( t, type ) ) {

		out.kind = argument_kind::OBJECT;
		out.type = type;
		out.value = fixed_values_keep ( t, made );

		return true;

	}

	seen = made.type != 0 ? fixed_values_scalar_operand ( t, made, start ) : seen;
	seen.place = start;
	out.value = fixed_values_hold ( t, seen );

	return true;

}

int32_t code::fixed_values_type ( translation& t, int32_t wanted, operand& given, int32_t place ) {

	if ( !closures_has_auto ( t, wanted ) && !types_is_dependent ( t.types, wanted ) )
		return wanted;

	if ( guides_class ( t, wanted ) >= 0 ) {

		stock::list < operand > arguments;

		arguments.push ( fixed_values_live ( t, given ) );

		return guides_choose ( t, wanted, arguments, guides_form::VALUES, place );

	}

	bool exact = closures_is_exact ( t, wanted );

	if ( exact && given.lvalue && given.kind == operand_kind::ADDRESS && piece_mark ( t.tokens [ given.place ], "(" ) )
		return types_reference ( t.types, given.type );

	if ( given.kind == operand_kind::OVERLOADS && !types_is_reference ( t.types, wanted ) )
		given = calls_only ( t, given );

	int32_t type = closures_deduce ( t, exact || !closures_has_auto ( t, wanted ) ? types_auto ( t.types ) : wanted, given );

	if ( type == 0 )
		read_problem ( t, place, "the type of this template argument cannot be told from its value" );

	return type;

}

bool code::fixed_values_allowed ( translation& t, int32_t type, const operand& given, int32_t place ) {

	bool whole = types_is_integer ( t.types, type ) || types_kind ( t.types, type ) == type_kind::ENUM;
	const type_entry aimed = types_at ( t.types, type );
	const type_entry from = types_at ( t.types, given.type );
	bool pointers = aimed.kind == type_kind::POINTER && from.kind == type_kind::POINTER;
	stock::writer message;

	if ( !( whole && types_is_floating ( t.types, given.type ) ) && !( pointers && !convert_same_unqualified ( t, aimed.base, from.base ) && types_kind ( t.types, aimed.base ) != type_kind::FUNCTION ) )
		return true;

	message.add ( "a template argument does not convert from " );
	scopes_write_type ( t, given.type, message );
	message.add ( " to " );
	scopes_write_type ( t, type, message );
	read_problem ( t, place, message );

	return false;

}

bool code::fixed_values_convert ( translation& t, int32_t type, const operand& given, int32_t place, fixed_value& out ) {

	bool scalar = fixed_values_scalar ( t, type );
	int32_t failures = t.quiet_failures;
	int32_t errors = t.errors;

	bool braced = given.kind == operand_kind::BRACED;

	if ( scalar && !braced && !types_is_reference ( t.types, type ) && given.kind != operand_kind::ADDRESS ) {

		bool discard = t.discard;

		t.discard = true;

		operand made = convert_to ( t, given, type, place, false );

		t.discard = discard;

		if ( expressions_is_bad ( made ) )
			return false;

		if ( made.kind == operand_kind::CONSTANT ) {

			out.type = type;
			out.global = made.global;
			out.number = made.number;

			if ( longs_is ( t, type ) )
				longs_bits ( t, made, out.number, out.high );
			else if ( types_is_floating ( t.types, type ) )
				stock::bytes_copy ( &out.number, &made.real, 8 );

			return true;

		}

	}

	constant_trial trial;
	init_place at;

	constants_open ( t, place, trial );
	at.address = trial.address;

	if ( !scalar )
		initialize_zero ( t, at, type, scopes_size ( t, type ) );

	if ( braced ) {

		int32_t back = t.at;

		t.at = given.place;
		aggregates_braced ( t, at, type, place );
		t.at = back;

	} else {

		initialize_from ( t, at, type, fixed_values_live ( t, given ), place );

	}

	bool fine = fixed_values_finish ( t, trial, type, out );

	if ( t.quiet_failures != failures || t.errors != errors )
		return false;

	return fine || fixed_values_refuse ( t, place );

}

bool code::fixed_values_settle ( translation& t, int32_t wanted, template_argument& value, int32_t place ) {

	operand given;
	int32_t scope = t.current;
	int32_t own = value.kind == argument_kind::OBJECT ? t.fixed_values [ static_cast < int32_t > ( value.value ) ].type : 0;

	if ( own != 0 && ( convert_same_unqualified ( t, own, wanted ) || ( types_kind ( t.types, wanted ) == type_kind::AUTO && guides_class ( t, wanted ) < 0 ) || ( types_is_dependent ( t.types, wanted ) && !closures_has_auto ( t, wanted ) ) ) ) {

		value.type = own;

		return fixed_names_known ( t, fixed_value ( t.fixed_values [ static_cast < int32_t > ( value.value ) ] ), place );

	}

	if ( own != 0 ) {

		given = fixed_values_operand ( t, static_cast < int32_t > ( value.value ), place );

	} else if ( value.kind == argument_kind::HELD ) {

		given = t.held_values [ static_cast < int32_t > ( value.value ) ].given;
		scope = t.held_values [ static_cast < int32_t > ( value.value ) ].scope;
		place = given.place;

	} else {

		given = convert_constant ( value.type, value.value );

	}

	given.named = value.named;
	given.lvalue = given.lvalue || value.named >= 0;

	int32_t type = fixed_values_type ( t, wanted, given, place );
	fixed_value made;

	if ( type == 0 )
		return false;

	if ( !types_is_reference ( t.types, type ) )
		type = types_unqualified ( t.types, type );

	int32_t current = t.current;

	t.current = scope;

	bool fine = fixed_values_allowed ( t, type, given, place ) && fixed_values_convert ( t, type, given, place, made );

	t.current = current;

	if ( !fine )
		return false;

	value.kind = argument_kind::VALUE;
	value.type = type;
	value.value = made.number;

	if ( made.global < 0 && fixed_values_scalar ( t, type ) && !types_is_floating ( t.types, type ) )
		return true;

	if ( !fixed_names_known ( t, made, place ) )
		return false;

	value.kind = argument_kind::OBJECT;
	value.value = fixed_values_keep ( t, made );

	return true;

}

bool code::fixed_values_internal ( const translation& t, int32_t index ) {

	const fixed_value& one = t.fixed_values [ index ];
	bool internal = linkage_internal_type ( t, one.type ) || ( one.global >= 0 && t.module.symbols [ one.global ].local );

	for ( const ir_relocation& aimed : one.relocations )
		internal = internal || t.module.symbols [ aimed.symbol ].local;

	return internal;

}