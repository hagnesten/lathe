#include "code/compile/front/sized_integers/sized_integers.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

bool code::sized_is ( const translation& t, int32_t type ) {

	return types_kind ( t.types, type ) == type_kind::SIZED;

}

int32_t code::sized_type ( translation& t, int64_t bits, bool is_unsigned, int32_t place ) {

	int32_t least = is_unsigned ? 1 : 2;

	if ( ( bits < least && bits > TYPES_LENGTH_DEPENDENT ) || bits > SIZED_MOST_BITS ) {

		stock::writer message;

		message.add ( is_unsigned ? "unsigned _BitInt" : "_BitInt" ).add ( " takes from " ).number ( least ).add ( " to " ).number ( SIZED_MOST_BITS ).add ( " bits" );
		read_problem ( t, place, message );

		return 0;

	}

	type_entry shape;

	shape.kind = type_kind::SIZED;
	shape.length = bits;
	shape.count = is_unsigned ? 1 : 0;

	return types_intern ( t.types, shape, nullptr, nullptr );

}

int32_t code::sized_literal ( translation& t, uint64_t value, bool is_unsigned ) {

	int32_t bits = value == 0 ? 1 : 64 - __builtin_clzll ( value );

	return sized_type ( t, is_unsigned ? bits : bits + 1, is_unsigned, t.at );

}

bool code::sized_read ( translation& t, int64_t& bits ) {

	t.at++;

	int32_t open = t.at;

	if ( !read_expect ( t, "(" ) )
		return false;

	int32_t close = read_close_of ( t, open );

	if ( t.pattern && templates_dependent ( t, t.at, close ) ) {

		bits = templates_length ( t, close );

	} else {

		operand given;

		if ( !expressions_constant ( t, given ) )
			return false;

		bits = given.number < 0 ? 0 : given.number;

	}

	return read_expect ( t, ")" );

}

int32_t code::sized_bits ( const translation& t, int32_t type ) {

	return sized_is ( t, type ) ? static_cast < int32_t > ( types_at ( t.types, type ).length ) : types_builtin_size ( t.types, type ) * 8;

}

int32_t code::sized_holder ( const translation& t, int32_t type ) {

	bool is_signed = types_is_signed ( t.types, type );

	switch ( types_builtin_size ( t.types, type ) ) {

		case 1: return types_builtin ( is_signed ? type_kind::SCHAR : type_kind::UCHAR );
		case 2: return types_builtin ( is_signed ? type_kind::SHORT : type_kind::USHORT );
		default: return sized_work ( t, type );

	}

}

int32_t code::sized_work ( const translation& t, int32_t type ) {

	bool is_signed = types_is_signed ( t.types, type );

	switch ( types_builtin_size ( t.types, type ) ) {

		case 8: return types_builtin ( is_signed ? type_kind::LLONG : type_kind::ULLONG );
		case 16: return types_builtin ( is_signed ? type_kind::INT128 : type_kind::UINT128 );
		default: return types_builtin ( is_signed ? type_kind::INT : type_kind::UINT );

	}

}

code::operand code::sized_open ( translation& t, const operand& value ) {

	operand held = value;

	held.type = sized_holder ( t, value.type );

	return convert_arithmetic ( t, held, sized_work ( t, value.type ) );

}

code::operand code::sized_close ( translation& t, const operand& value, int32_t type ) {

	int32_t work = sized_work ( t, type );
	operand made = convert_arithmetic ( t, value, work );
	int32_t spare = types_builtin_size ( t.types, work ) * 8 - sized_bits ( t, type );

	if ( made.kind == operand_kind::CONSTANT && spare > 0 && sized_bits ( t, type ) > 64 && made.number < 0 && !types_is_signed ( t.types, type ) ) {

		made.value = convert_materialize ( t, made );
		made.kind = operand_kind::VALUE;

	}

	if ( made.kind == operand_kind::CONSTANT ) {

		made.number = convert_wrap ( t, made.number, type );

	} else {

		if ( spare > 0 ) {

			ir_type width = lower_type ( t, work );
			int32_t raised = lower_add ( t, ir_op::SHL, width, made.value, lower_constant ( t, width, spare ) );

			made.value = lower_add ( t, types_is_signed ( t.types, type ) ? ir_op::SHR_S : ir_op::SHR_U, width, raised, lower_constant ( t, width, spare ) );

		}

		made = convert_arithmetic ( t, made, sized_holder ( t, type ) );

	}

	made.type = types_unqualified ( t.types, type );

	return made;

}

code::operand code::sized_settled ( translation& t, const operand& value ) {

	if ( sized_bits ( t, value.type ) == types_builtin_size ( t.types, value.type ) * 8 )
		return value;

	return sized_close ( t, sized_open ( t, value ), value.type );

}

int32_t code::sized_common ( translation& t, int32_t a, int32_t b ) {

	int32_t left = convert_promote ( t, a );
	int32_t right = convert_promote ( t, b );
	int32_t left_bits = sized_bits ( t, left );
	int32_t right_bits = sized_bits ( t, right );

	if ( left_bits != right_bits )
		return left_bits > right_bits ? left : right;

	if ( sized_is ( t, left ) && sized_is ( t, right ) )
		return types_is_signed ( t.types, left ) ? right : left;

	int32_t whole = sized_is ( t, left ) ? right : left;
	bool is_unsigned = !types_is_signed ( t.types, left ) || !types_is_signed ( t.types, right );

	if ( !is_unsigned || !types_is_signed ( t.types, whole ) )
		return whole;

	switch ( types_kind ( t.types, whole ) ) {

		case type_kind::INT: return types_builtin ( type_kind::UINT );
		case type_kind::LONG: return types_builtin ( type_kind::ULONG );
		case type_kind::LLONG: return types_builtin ( type_kind::ULLONG );
		default: return types_builtin ( type_kind::UINT128 );

	}

}

void code::sized_write ( const translation& t, int32_t type, stock::writer& out ) {

	out.add ( types_is_signed ( t.types, type ) ? "_BitInt(" : "unsigned _BitInt(" ).number ( sized_bits ( t, type ) ).letter ( ')' );

}