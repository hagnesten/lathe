#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"

uint16_t stock::half_from_float ( float value ) {

	uint32_t bits = float_bits ( value );
	uint16_t sign = static_cast < uint16_t > ( ( bits >> 16 ) & 0x8000u );
	uint32_t size = bits & 0x7FFFFFFFu;

	if ( size >= 0x7F800000u )
		return static_cast < uint16_t > ( sign | ( size > 0x7F800000u ? 0x7E00u : 0x7C00u ) );

	if ( size >= 0x477FF000u )
		return static_cast < uint16_t > ( sign | 0x7C00u );

	if ( size < 0x33000001u )
		return sign;

	int32_t exponent = static_cast < int32_t > ( size >> 23 ) - 127;
	uint32_t part = ( size & 0x7FFFFFu ) | 0x800000u;
	int32_t shift = exponent < -14 ? 13 + ( -14 - exponent ) : 13;
	uint32_t kept = part >> shift;
	uint32_t rest = part & ( ( 1u << shift ) - 1u );
	uint32_t half = 1u << ( shift - 1 );

	if ( rest > half || ( rest == half && ( kept & 1u ) != 0 ) )
		kept++;

	if ( exponent < -14 )
		return static_cast < uint16_t > ( sign | kept );

	uint32_t made = ( static_cast < uint32_t > ( exponent + 15 ) << 10 ) + ( kept - 0x400u );

	return static_cast < uint16_t > ( sign | made );

}

float stock::half_to_float ( uint16_t bits ) {

	uint32_t sign = static_cast < uint32_t > ( bits & 0x8000u ) << 16;
	uint32_t exponent = ( bits >> 10 ) & 0x1Fu;
	uint32_t part = bits & 0x3FFu;

	if ( exponent == 0x1Fu )
		return float_from_bits ( sign | 0x7F800000u | ( part << 13 ) );

	if ( exponent == 0 ) {

		float size = static_cast < float > ( part ) * 5.9604644775390625e-8f;

		return float_from_bits ( float_bits ( size ) | sign );

	}

	return float_from_bits ( sign | ( ( exponent + 112u ) << 23 ) | ( part << 13 ) );

}

uint32_t stock::small_float_from_float ( float value, int32_t mantissa_bits ) {

	if ( value != value )
		return ( 0x1Fu << mantissa_bits ) | 1u;

	if ( !( value > 0.0f ) )
		return 0;

	uint32_t bits = float_bits ( value );

	if ( bits >= 0x7F800000u )
		return 0x1Fu << mantissa_bits;

	int32_t exponent = static_cast < int32_t > ( bits >> 23 ) - 127;
	uint32_t part = ( bits & 0x7FFFFFu ) | 0x800000u;
	int32_t shift = 23 - mantissa_bits + ( exponent < -14 ? -14 - exponent : 0 );

	if ( shift > 24 )
		return 0;

	uint32_t kept = part >> shift;
	uint32_t rest = part & ( ( 1u << shift ) - 1u );
	uint32_t half = 1u << ( shift - 1 );

	if ( rest > half || ( rest == half && ( kept & 1u ) != 0 ) )
		kept++;

	uint32_t one = 1u << mantissa_bits;

	if ( exponent < -14 )
		return kept;

	uint32_t made = ( static_cast < uint32_t > ( exponent + 15 ) << mantissa_bits ) + ( kept - one );
	uint32_t most = ( 0x1Eu << mantissa_bits ) | ( one - 1u );

	return made > most ? most : made;

}

float stock::small_float_to_float ( uint32_t bits, int32_t mantissa_bits ) {

	uint32_t exponent = bits >> mantissa_bits;
	uint32_t part = bits & ( ( 1u << mantissa_bits ) - 1u );

	if ( exponent == 0x1Fu )
		return part != 0 ? float_nan : float_infinity;

	if ( exponent == 0 )
		return static_cast < float > ( part ) * scale_exponent ( 1.0f, -14 - mantissa_bits );

	return float_from_bits ( ( ( exponent + 112u ) << 23 ) | ( part << ( 23 - mantissa_bits ) ) );

}