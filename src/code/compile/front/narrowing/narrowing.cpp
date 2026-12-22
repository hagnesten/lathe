#include "code/compile/front/narrowing/narrowing.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"
#include "stock/strings/writer/writer.h"

bool code::narrowing_fits_integer ( const translation& t, const operand& value, int32_t to ) {

	bool from_signed = types_is_signed ( t.types, value.type );
	bool to_signed = types_is_signed ( t.types, to );

	if ( types_kind ( t.types, to ) == type_kind::BOOL )
		return value.number == 0 || value.number == 1;

	if ( convert_wrap ( t, value.number, to ) != value.number )
		return false;

	return from_signed == to_signed || value.number >= 0;

}

bool code::narrowing_fits_always ( const translation& t, const operand& value, int32_t to ) {

	int32_t from = value.type;

	if ( types_kind ( t.types, from ) == type_kind::ENUM )
		from = t.enums [ types_at ( t.types, from ).entity ].underlying;

	if ( types_kind ( t.types, from ) == type_kind::BOOL )
		return true;

	bool from_signed = types_is_signed ( t.types, from );
	bool to_signed = types_is_signed ( t.types, to );
	int32_t from_bits = value.bits.count > 0 ? value.bits.count : types_builtin_size ( types_kind ( t.types, from ) ) * 8;
	int32_t to_bits = types_kind ( t.types, to ) == type_kind::BOOL ? 1 : types_builtin_size ( types_kind ( t.types, to ) ) * 8;

	if ( from_signed == to_signed )
		return from_bits <= to_bits;

	return to_signed && from_bits < to_bits;

}

bool code::narrowing_loses ( const translation& t, const operand& value, int32_t to ) {

	type_kind from_kind = types_kind ( t.types, value.type );
	bool known = value.kind == operand_kind::CONSTANT && value.global < 0;
	bool to_float = types_is_floating ( t.types, to );

	if ( from_kind == type_kind::POINTER || from_kind == type_kind::MEMBER )
		return types_kind ( t.types, to ) == type_kind::BOOL;

	if ( !convert_counts ( t, value.type ) || !types_is_arithmetic ( t.types, to ) )
		return false;

	if ( types_is_floating ( t.types, value.type ) ) {

		if ( !to_float )
			return true;

		if ( types_kind ( t.types, to ) >= from_kind )
			return false;

		return !known || ( types_kind ( t.types, to ) == type_kind::FLOAT && value.real - value.real == 0.0 && ( value.real > 0x1.fffffep127 || value.real < -0x1.fffffep127 ) );

	}

	if ( !to_float )
		return known ? !narrowing_fits_integer ( t, value, to ) : !narrowing_fits_always ( t, value, to );

	if ( !known )
		return true;

	bool is_signed = types_is_signed ( t.types, value.type );
	double real = convert_float_value ( t, value );

	if ( types_kind ( t.types, to ) == type_kind::FLOAT )
		real = static_cast < double > ( static_cast < float > ( real ) );

	if ( is_signed )
		return real >= 0x1p63 || static_cast < int64_t > ( real ) != value.number;

	return real >= 0x1p64 || static_cast < uint64_t > ( real ) != static_cast < uint64_t > ( value.number );

}

bool code::narrowing_known ( translation& t, int32_t start, operand& value ) {

	int32_t end = t.at;
	int32_t failures = t.quiet_failures;

	t.at = start;
	t.quiet++;

	bool known = expressions_constant ( t, value );

	t.quiet--;
	t.quiet_failures = failures;
	t.at = end;

	return known;

}

code::operand code::narrowing_checked ( translation& t, const operand& given, int32_t to, bool direct, int32_t start ) {

	int32_t target = types_unqualified ( t.types, to );
	int32_t plain = target;

	if ( types_kind ( t.types, target ) == type_kind::ENUM ) {

		const enumeration& one = t.enums [ types_at ( t.types, target ).entity ];

		if ( !direct || !one.fixed || !convert_counts ( t, given.type ) || convert_same_unqualified ( t, given.type, target ) )
			return given;

		plain = one.underlying;

	}

	operand value = given;

	if ( narrowing_loses ( t, given, plain ) && ( given.kind == operand_kind::CONSTANT || !narrowing_known ( t, start, value ) || narrowing_loses ( t, value, plain ) ) ) {

		stock::writer message;

		if ( value.kind == operand_kind::CONSTANT && value.global < 0 && !types_is_floating ( t.types, value.type ) ) {

			message.number ( value.number ).add ( " does not fit " );

		} else {

			scopes_write_type ( t, given.type, message );
			message.add ( " does not always fit " );

		}

		scopes_write_type ( t, to, message );
		message.add ( ", so { } refuses it without a cast" );
		read_problem ( t, start, message );

		return operand ( );

	}

	return plain == target ? given : convert_to ( t, given, target, start, true );

}