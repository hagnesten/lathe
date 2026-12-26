#include "code/compile/front/bitfields/bitfields.h"
#include "code/compile/front/sized_integers/sized_integers.h"

#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

bool code::bitfields_width ( translation& t, int32_t type, bool named, int32_t place, int32_t& width ) {

	operand given;
	int64_t most = types_kind ( t.types, type ) == type_kind::BOOL && t.c_year > 0 ? 1 : scopes_size ( t, type ) * 8;

	if ( ( !types_is_integer ( t.types, type ) && types_kind ( t.types, type ) != type_kind::ENUM ) || most > 64 ) {

		read_problem ( t, place, "a bit-field needs an integer or an enum of at most 64 bits" );

		return false;

	}

	if ( !expressions_constant ( t, given ) )
		return false;

	if ( given.number < 0 || given.number > most || ( named && given.number == 0 ) ) {

		read_problem ( t, place, given.number > most ? "this bit-field is wider than its type" : "a bit-field with a name needs at least one bit" );

		return false;

	}

	width = static_cast < int32_t > ( given.number );

	return true;

}

code::ir_type code::bitfields_unit ( const bit_span& bits ) {

	return bits.bytes == 8 ? ir_type::I64 : bits.bytes == 4 ? ir_type::I32 : bits.bytes == 2 ? ir_type::I16 : ir_type::I8;

}

int32_t code::bitfields_read ( translation& t, int32_t value, int32_t type, const bit_span& bits ) {

	ir_type unit = bitfields_unit ( bits );
	ir_type made = lower_type ( t, type );
	ir_type wide = unit == ir_type::I64 || made == ir_type::I64 ? ir_type::I64 : ir_type::I32;
	int32_t width = wide == ir_type::I64 ? 64 : 32;
	int32_t whole = types_at ( t.types, type ).kind == type_kind::ENUM ? t.enums [ types_at ( t.types, type ).entity ].underlying : type;

	if ( unit != wide )
		value = lower_add ( t, ir_op::EXTEND_U, wide, value );

	value = lower_add ( t, ir_op::SHL, wide, value, lower_constant ( t, wide, width - bits.first - bits.count ) );
	value = lower_add ( t, types_is_signed ( t.types, whole ) ? ir_op::SHR_S : ir_op::SHR_U, wide, value, lower_constant ( t, wide, width - bits.count ) );

	return made == wide ? value : lower_add ( t, ir_op::TRUNCATE, made, value );

}

void code::bitfields_store ( translation& t, const operand& target, int32_t value ) {

	if ( target.bits.count == 0 ) {

		lower_store ( t, target.value, value );

		return;

	}

	ir_type unit = bitfields_unit ( target.bits );
	ir_type given = lower_type ( t, target.type );
	ir_type wide = unit == ir_type::I64 || given == ir_type::I64 ? ir_type::I64 : ir_type::I32;
	uint64_t mask = ~0ull >> ( 64 - target.bits.count );
	int32_t old = lower_load ( t, unit, target.value );

	if ( unit != wide )
		old = lower_add ( t, ir_op::EXTEND_U, wide, old );

	if ( given != wide )
		value = lower_add ( t, ir_op::EXTEND_U, wide, value );

	old = lower_add ( t, ir_op::AND, wide, old, lower_constant ( t, wide, static_cast < int64_t > ( ~( mask << target.bits.first ) ) ) );
	value = lower_add ( t, ir_op::AND, wide, value, lower_constant ( t, wide, static_cast < int64_t > ( mask ) ) );
	value = lower_add ( t, ir_op::OR, wide, old, lower_add ( t, ir_op::SHL, wide, value, lower_constant ( t, wide, target.bits.first ) ) );
	lower_store ( t, target.value, unit == wide ? value : lower_add ( t, ir_op::TRUNCATE, unit, value ) );

}

int64_t code::bitfields_number ( int64_t unit, const bit_span& bits, bool is_signed ) {

	uint64_t high = static_cast < uint64_t > ( unit ) << ( 64 - bits.first - bits.count );

	return is_signed ? static_cast < int64_t > ( high ) >> ( 64 - bits.count ) : static_cast < int64_t > ( high >> ( 64 - bits.count ) );

}

void code::bitfields_write_constant ( uint8_t* bytes, const bit_span& bits, int64_t number ) {

	uint64_t unit = 0;
	uint64_t mask = ~0ull >> ( 64 - bits.count );

	stock::bytes_copy ( &unit, bytes, bits.bytes );
	unit = ( unit & ~( mask << bits.first ) ) | ( ( static_cast < uint64_t > ( number ) & mask ) << bits.first );
	stock::bytes_copy ( bytes, &unit, bits.bytes );

}

code::operand code::bitfields_promoted ( translation& t, const operand& from ) {

	operand value = convert_value ( t, from );
	bool whole = from.bits.count == 32 && !types_is_signed ( t.types, from.type );

	if ( from.bits.count == 0 || from.bits.count > 32 || ( t.c_year == 0 && types_kind ( t.types, from.type ) == type_kind::ENUM ) || sized_is ( t, from.type ) )
		return value;

	return convert_arithmetic ( t, value, types_builtin ( whole ? type_kind::UINT : type_kind::INT ) );

}