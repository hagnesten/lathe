#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/tables/tables.h"

stock::double_double stock::atan_unit ( double_double ratio ) {

	int32_t index = static_cast < int32_t > ( ratio.high * 64.0 + 0.5 );
	double center = static_cast < double > ( index ) * 0x1p-6;
	double_double above = two_sum ( ratio.high - center, ratio.low );
	double_double beside = ( two_product ( ratio.high, center ) + ratio.low * center ) + 1.0;
	double_double turn = above / beside;
	double t = turn.high;
	double z = t * t;
	double tail = t * z * ( -0x1.5555555555555p-2 + z * ( 0x1.999999999999ap-3 + z * ( -0x1.2492492492492p-3 + z * ( 0x1.c71c71c71c71cp-4 + z * ( -0x1.745d1745d1746p-4 + z * 0x1.3b13b13b13b14p-4 ) ) ) ) );

	return ( double_double { atan_table [ index * 2 ], atan_table [ index * 2 + 1 ] } + turn ) + tail;

}

stock::double_double stock::atan_ratio ( double_double above, double_double beside ) {

	if ( above.high <= beside.high )
		return atan_unit ( above / beside );

	return half_pi_parts - atan_unit ( beside / above );

}

float stock::atan ( float value ) {

	return static_cast < float > ( atan ( static_cast < double > ( value ) ) );

}

double stock::atan ( double value ) {

	if ( value != value )
		return double_nan;

	double size = abs ( value );

	if ( size < 0x1p-27 )
		return value;

	if ( size > 0x1p60 )
		return copy_sign ( ( half_pi_parts - 1.0 / size ).high, value );

	return copy_sign ( atan_ratio ( { size, 0.0 }, { 1.0, 0.0 } ).high, value );

}

float stock::atan2 ( float y, float x ) {

	return static_cast < float > ( atan2 ( static_cast < double > ( y ), static_cast < double > ( x ) ) );

}

double stock::atan2 ( double y, double x ) {

	if ( y != y || x != x )
		return double_nan;

	if ( y == 0.0 )
		return is_negative ( x ) ? copy_sign ( pi_parts.high, y ) : y;

	if ( x == 0.0 )
		return copy_sign ( half_pi_parts.high, y );

	if ( is_infinite ( x ) ) {

		if ( is_infinite ( y ) )
			return copy_sign ( x > 0.0 ? pi_parts.high * 0.25 : ( pi_parts * 0.75 ).high, y );

		return copy_sign ( x > 0.0 ? 0.0 : pi_parts.high, y );

	}

	if ( is_infinite ( y ) )
		return copy_sign ( half_pi_parts.high, y );

	double above = abs ( y );
	double beside = abs ( x );
	int32_t above_exponent = 0;
	int32_t beside_exponent = 0;
	double_double angle;

	split_exponent ( above, above_exponent );
	split_exponent ( beside, beside_exponent );

	if ( above_exponent - beside_exponent > 60 ) {

		angle = half_pi_parts - beside / above;

	} else if ( above_exponent - beside_exponent < -60 ) {

		if ( !is_negative ( x ) )
			return copy_sign ( above / beside, y );

		angle = { above / beside, 0.0 };

	} else {

		int32_t shift = 1 - beside_exponent;

		angle = atan_ratio ( { scale_exponent ( above, shift ), 0.0 }, { scale_exponent ( beside, shift ), 0.0 } );

	}

	if ( is_negative ( x ) )
		angle = pi_parts - angle;

	return copy_sign ( angle.high, y );

}

float stock::asin ( float value ) {

	return static_cast < float > ( asin ( static_cast < double > ( value ) ) );

}

double stock::asin ( double value ) {

	double size = abs ( value );

	if ( !( size <= 1.0 ) )
		return double_nan;

	if ( size < 0x1p-26 )
		return value;

	double_double root = sqrt ( double_double { 1.0, 0.0 } - two_product ( size, size ) );

	return copy_sign ( atan_ratio ( { size, 0.0 }, root ).high, value );

}

float stock::acos ( float value ) {

	return static_cast < float > ( acos ( static_cast < double > ( value ) ) );

}

double stock::acos ( double value ) {

	double size = abs ( value );

	if ( !( size <= 1.0 ) )
		return double_nan;

	double_double root = sqrt ( double_double { 1.0, 0.0 } - two_product ( size, size ) );
	double_double angle = atan_ratio ( root, { size, 0.0 } );

	if ( value < 0.0 )
		angle = pi_parts - angle;

	return angle.high;

}