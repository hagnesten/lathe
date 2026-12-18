#include "stock/math/fixed/fixed.h"
#include "stock/math/scalar/scalar.h"

stock::fixed stock::fixed_of ( int32_t whole ) {

	return { static_cast < int64_t > ( static_cast < uint64_t > ( static_cast < int64_t > ( whole ) ) << FIXED_SHIFT ) };

}

stock::fixed stock::fixed_of ( double value ) {

	if ( is_nan ( value ) )
		return { 0 };

	double scaled = round_even ( value * static_cast < double > ( FIXED_ONE ) );

	if ( scaled >= 9223372036854775807.0 )
		return { FIXED_MOST };

	if ( scaled <= -9223372036854775808.0 )
		return { FIXED_LEAST };

	return { static_cast < int64_t > ( scaled ) };

}

double stock::fixed_real ( fixed a ) {

	int64_t high = a.raw >> FIXED_SHIFT;
	uint64_t low = static_cast < uint64_t > ( a.raw ) & 0xFFFFFFFFull;

	return static_cast < double > ( high ) + static_cast < double > ( low ) * ( 1.0 / 4294967296.0 );

}

int32_t stock::fixed_whole ( fixed a ) {

	return static_cast < int32_t > ( a.raw >> FIXED_SHIFT );

}

stock::fixed stock::operator + ( fixed a, fixed b ) {

	return fixed_saturate ( static_cast < __int128 > ( a.raw ) + b.raw );

}

stock::fixed stock::operator - ( fixed a, fixed b ) {

	return fixed_saturate ( static_cast < __int128 > ( a.raw ) - b.raw );

}

stock::fixed stock::operator - ( fixed a ) {

	return fixed_saturate ( -static_cast < __int128 > ( a.raw ) );

}

stock::fixed stock::operator * ( fixed a, fixed b ) {

	__int128 product = static_cast < __int128 > ( a.raw ) * b.raw;
	__int128 half = static_cast < __int128 > ( 1 ) << ( FIXED_SHIFT - 1 );

	return fixed_saturate ( ( product + half ) >> FIXED_SHIFT );

}

stock::fixed stock::operator / ( fixed a, fixed b ) {

	if ( b.raw == 0 )
		return { a.raw < 0 ? FIXED_LEAST : a.raw > 0 ? FIXED_MOST : 0 };

	bool negative = ( a.raw < 0 ) != ( b.raw < 0 );
	unsigned __int128 top = static_cast < unsigned __int128 > ( a.raw < 0 ? -static_cast < __int128 > ( a.raw ) : static_cast < __int128 > ( a.raw ) ) << FIXED_SHIFT;
	unsigned __int128 bottom = static_cast < unsigned __int128 > ( b.raw < 0 ? -static_cast < __int128 > ( b.raw ) : static_cast < __int128 > ( b.raw ) );
	unsigned __int128 quotient = 0;
	unsigned __int128 left = 0;

	for ( int32_t bit = 95; bit >= 0; bit-- ) {

		left = ( left << 1 ) | ( ( top >> bit ) & 1u );

		if ( left >= bottom ) {

			left -= bottom;
			quotient |= static_cast < unsigned __int128 > ( 1 ) << bit;

		}

	}

	if ( left * 2 >= bottom )
		quotient++;

	__int128 signed_quotient = quotient > static_cast < unsigned __int128 > ( FIXED_MOST ) + 1 ? static_cast < __int128 > ( FIXED_MOST ) + 2 : static_cast < __int128 > ( quotient );

	return fixed_saturate ( negative ? -signed_quotient : signed_quotient );

}

stock::fixed stock::fixed_saturate ( __int128 value ) {

	if ( value > static_cast < __int128 > ( FIXED_MOST ) )
		return { FIXED_MOST };

	if ( value < static_cast < __int128 > ( FIXED_LEAST ) )
		return { FIXED_LEAST };

	return { static_cast < int64_t > ( value ) };

}

stock::fixed stock::fixed_floor ( fixed a ) {

	return { static_cast < int64_t > ( static_cast < uint64_t > ( a.raw ) & ~0xFFFFFFFFull ) };

}

stock::fixed stock::fixed_ceil ( fixed a ) {

	fixed down = fixed_floor ( a );

	return down.raw == a.raw ? down : down + fixed_of ( 1 );

}

stock::fixed stock::fixed_round ( fixed a ) {

	return fixed_floor ( a + fixed_raw ( FIXED_ONE / 2 ) );

}

stock::fixed stock::fixed_abs ( fixed a ) {

	return a.raw < 0 ? -a : a;

}

stock::fixed stock::fixed_sqrt ( fixed a ) {

	if ( a.raw <= 0 )
		return { 0 };

	unsigned __int128 value = static_cast < unsigned __int128 > ( a.raw ) << FIXED_SHIFT;
	unsigned __int128 root = 0;
	unsigned __int128 bit = static_cast < unsigned __int128 > ( 1 ) << 94;

	while ( bit > value )
		bit >>= 2;

	while ( bit != 0 ) {

		if ( value >= root + bit ) {

			value -= root + bit;
			root = ( root >> 1 ) + bit;

		} else {

			root >>= 1;

		}

		bit >>= 2;

	}

	if ( value > root )
		root++;

	return { static_cast < int64_t > ( root ) };

}

stock::fixed stock::fixed_lerp ( fixed from, fixed to, fixed amount ) {

	return from + ( to - from ) * amount;

}