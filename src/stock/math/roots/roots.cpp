#include "stock/math/roots/roots.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/tables/tables.h"

float stock::cbrt ( float value ) {

	return static_cast < float > ( cbrt ( static_cast < double > ( value ) ) );

}

double stock::cbrt ( double value ) {

	if ( value != value )
		return double_nan;

	if ( value == 0.0 || is_infinite ( value ) )
		return value;

	int32_t exponent = 0;
	double fraction = split_exponent ( abs ( value ), exponent ) * 2.0;
	int32_t power = exponent - 1;
	int32_t third = power >= 0 ? power / 3 : -( ( 2 - power ) / 3 );
	int32_t rest = power - third * 3;
	double target = scale_exponent ( fraction, rest );
	double guess = 0.622051 + fraction * ( 0.436963 - fraction * 0.059014 );

	if ( rest == 1 )
		guess *= cube_root_two;
	else if ( rest == 2 )
		guess *= cube_root_four;

	for ( int32_t i = 0; i < 3; i++ )
		guess = guess - ( guess * guess * guess - target ) / ( 3.0 * guess * guess );

	double_double square = two_product ( guess, guess );
	double_double cube = two_product ( square.high, guess );

	cube.low += square.low * guess;

	double miss = ( target - cube.high ) - cube.low;

	guess = guess + miss / ( 3.0 * guess * guess );

	return copy_sign ( scale_exponent ( guess, third ), value );

}

float stock::hypot ( float x, float y ) {

	return static_cast < float > ( hypot ( static_cast < double > ( x ), static_cast < double > ( y ) ) );

}

double stock::hypot ( double x, double y ) {

	if ( is_infinite ( x ) || is_infinite ( y ) )
		return double_infinity;

	if ( x != x || y != y )
		return double_nan;

	double large = abs ( x );
	double small = abs ( y );

	if ( large < small ) {

		double swap = large;

		large = small;
		small = swap;

	}

	if ( small == 0.0 )
		return large;

	int32_t large_exponent = 0;
	int32_t small_exponent = 0;

	split_exponent ( large, large_exponent );
	split_exponent ( small, small_exponent );

	if ( large_exponent - small_exponent > 60 )
		return large;

	int32_t shift = 1 - large_exponent;
	double wide = scale_exponent ( large, shift );
	double narrow = scale_exponent ( small, shift );
	double_double root = sqrt ( two_product ( wide, wide ) + two_product ( narrow, narrow ) );

	return scale_exponent ( root.high, -shift );

}