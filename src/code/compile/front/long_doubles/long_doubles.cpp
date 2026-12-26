#include "code/compile/front/long_doubles/long_doubles.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"
#include "code/compile/middle/optimize/optimize.h"

bool code::longs_is ( const translation& t, int32_t type ) {

	return ir_is_long_real ( lower_type ( t, type ) );

}

bool code::longs_is_kind ( int32_t type ) {

	return type == types_builtin ( type_kind::LDOUBLE ) || type == types_builtin ( type_kind::FLOAT128 );

}

bool code::longs_known ( const translation& t, const operand& from ) {

	bool number = types_is_floating ( t.types, from.type ) || !( types_builtin_size ( t.types, from.type ) == 16 && !types_is_signed ( t.types, from.type ) && from.number < 0 );

	return from.kind == operand_kind::CONSTANT && from.global < 0 && number;

}

code::long_real code::longs_of ( const translation& t, const operand& from ) {

	int32_t type = from.type;

	if ( longs_is ( t, type ) )
		return long_reals_read ( ir_type::F128, from.long_low, from.long_high );

	if ( types_is_floating ( t.types, type ) )
		return long_reals_read ( ir_type::F64, optimize_bits ( ir_type::F64, from.real ), 0 );

	if ( types_kind ( t.types, type ) == type_kind::ENUM )
		type = t.enums [ types_at ( t.types, type ).entity ].underlying;

	bool negative = types_is_signed ( t.types, type ) && from.number < 0;

	return long_reals_whole ( negative ? 0ull - static_cast < uint64_t > ( from.number ) : static_cast < uint64_t > ( from.number ), negative );

}

code::operand code::longs_constant ( const translation& t, int32_t type, const long_real& value ) {

	int64_t low = 0;
	int64_t high = 0;

	long_reals_write ( lower_type ( t, type ), value, low, high );

	return longs_from_bits ( t, type, low, high );

}

void code::longs_bits ( const translation& t, const operand& from, int64_t& low, int64_t& high ) {

	long_reals_write ( lower_type ( t, from.type ), longs_of ( t, from ), low, high );

}

code::operand code::longs_from_bits ( const translation& t, int32_t type, int64_t low, int64_t high ) {

	ir_type width = lower_type ( t, type );
	operand made;

	made.kind = operand_kind::CONSTANT;
	made.type = type;

	if ( !ir_is_long_real ( width ) )
		return convert_real ( type, optimize_real ( width, low ) );

	made.real = long_reals_double ( width, low, high );
	long_reals_write ( ir_type::F128, long_reals_read ( width, low, high ), made.long_low, made.long_high );

	return made;

}

int32_t code::longs_lower ( translation& t, const operand& from ) {

	ir_function* into = lower_function ( t );
	int64_t low = 0;
	int64_t high = 0;

	if ( !into )
		return -1;

	longs_bits ( t, from, low, high );

	return ir_long_real ( *into, lower_type ( t, from.type ), low, high );

}

bool code::longs_convert ( const translation& t, const operand& from, int32_t type, operand& out ) {

	if ( !( longs_is ( t, from.type ) || longs_is ( t, type ) ) || !longs_known ( t, from ) )
		return false;

	long_real value = longs_of ( t, from );

	if ( types_is_floating ( t.types, type ) ) {

		out = longs_constant ( t, type, value );

		return true;

	}

	int32_t plain = types_kind ( t.types, type ) == type_kind::ENUM ? t.enums [ types_at ( t.types, type ).entity ].underlying : type;
	int32_t size = types_builtin_size ( t.types, plain );
	bool is_signed = types_is_signed ( t.types, plain );

	if ( size == 16 && !long_reals_fits ( value, 8, true ) )
		return false;

	out = convert_constant ( type, convert_wrap ( t, long_reals_trim ( value, size == 16 ? 8 : size, is_signed || size == 16 ), type ) );

	return true;

}

code::operand code::longs_missing ( translation& t, int32_t type, uint64_t payload, bool quiet ) {

	ir_type width = lower_type ( t, type );
	bool tops = width == ir_type::F80;
	uint64_t head = tops ? 0x8000000000000000ull : 0x7FFF000000000000ull;
	uint64_t mark = quiet ? tops ? 1ull << 62 : 1ull << 47 : payload == 0 ? tops ? 1ull << 61 : 1ull << 46 : 0;
	int64_t low = static_cast < int64_t > ( tops ? head | mark | ( payload & 0x3FFFFFFFFFFFFFFFull ) : payload );
	int64_t high = static_cast < int64_t > ( tops ? 0x7FFF : head | mark );
	ir_function* into = lower_function ( t );
	operand made;

	if ( quiet )
		return longs_from_bits ( t, type, low, high );

	made.kind = operand_kind::VALUE;
	made.type = type;
	made.value = into ? ir_long_real ( *into, width, low, high ) : -1;

	return made;

}

int32_t code::longs_size ( translation& t, ir_type width, int32_t value ) {

	int32_t slot = lower_slot ( t, 16, 16 );
	int32_t top = lower_offset ( t, slot, width == ir_type::F80 ? 8 : 14 );

	lower_store ( t, slot, value );
	lower_store ( t, top, lower_add ( t, ir_op::AND, ir_type::I16, lower_load ( t, ir_type::I16, top ), lower_constant ( t, ir_type::I16, 0x7FFF ) ) );

	return lower_load ( t, width, slot );

}

int32_t code::longs_sign ( translation& t, ir_type width, int32_t value ) {

	int32_t slot = lower_slot ( t, 16, 16 );

	lower_store ( t, slot, value );

	int32_t top = lower_add ( t, ir_op::EXTEND_U, ir_type::I32, lower_load ( t, ir_type::I16, lower_offset ( t, slot, width == ir_type::F80 ? 8 : 14 ) ) );

	return lower_add ( t, ir_op::SHR_U, ir_type::I32, top, lower_constant ( t, ir_type::I32, 15 ) );

}

int32_t code::longs_least ( translation& t, ir_type width ) {

	ir_function* into = lower_function ( t );

	if ( !into )
		return -1;

	return width == ir_type::F80 ? ir_long_real ( *into, width, LATHE_INT64_LEAST, 1 ) : ir_long_real ( *into, width, 0, 1ll << 48 );

}

int32_t code::longs_returned ( translation& t, int32_t result ) {

	int32_t inner = result;
	int32_t count = 1;

	if ( t.module.processor != os::processor_kind::X64 || t.module.system != os::system_kind::LINUX || !types_is_record ( t.types, result ) )
		return 0;

	if ( t.records [ types_at ( t.types, result ).entity ].complex_part == types_builtin ( type_kind::LDOUBLE ) )
		return LONG_DOUBLES_PAIR;

	while ( count == 1 && ( types_is_record ( t.types, inner ) || types_kind ( t.types, inner ) == type_kind::ARRAY ) ) {

		const type_entry one = types_at ( t.types, inner );

		if ( one.kind == type_kind::ARRAY ) {

			count = one.length == 1 ? 1 : 0;
			inner = one.base;

			continue;

		}

		const record& holder = t.records [ one.entity ];

		inner = 0;

		for ( int32_t index : holder.bases ) {

			count = scopes_empty ( t, index ) ? count : inner != 0 ? 0 : count;
			inner = scopes_empty ( t, index ) ? inner : t.records [ index ].type;

		}

		for ( int32_t index : holder.fields ) {

			count = inner != 0 || t.fields [ index ].is_bits ? 0 : count;
			inner = t.fields [ index ].type;

		}

	}

	return count == 1 && inner != 0 && lower_type ( t, inner ) == ir_type::F80 ? 1 : 0;

}