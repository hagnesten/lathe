#include "stock/math/hyperbolic/hyperbolic.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

void stock::hyperbolic_parts ( double size, double_double& grow, double_double& shrink ) {

	int32_t exponent = 0;
	double_double rise = exp_parts ( size, 0.0, exponent );
	double scale = scale_exponent ( 1.0, exponent );

	grow = { rise.high * scale, rise.low * scale };
	shrink = double_double { 1.0, 0.0 } / grow;

}

float stock::sinh ( float value ) {

	return static_cast < float > ( sinh ( static_cast < double > ( value ) ) );

}

double stock::sinh ( double value ) {

	if ( value != value )
		return double_nan;

	double size = abs ( value );

	if ( size < 0x1p-26 )
		return value;

	if ( size > 711.0 )
		return copy_sign ( double_infinity, value );

	double result = 0.0;

	if ( size < 0.125 ) {

		double z = size * size;

		result = size + size * z * ( 0x1.5555555555555p-3 + z * ( 0x1.1111111111111p-7 + z * ( 0x1.a01a01a01a01ap-13 + z * ( 0x1.71de3a556c734p-19 + z * ( 0x1.ae64567f544e4p-26 + z * 0x1.6124613a86d09p-33 ) ) ) ) );

	} else if ( size < 22.0 ) {

		double_double grow;
		double_double shrink;

		hyperbolic_parts ( size, grow, shrink );
		result = ( ( grow - shrink ) * 0.5 ).high;

	} else {

		int32_t exponent = 0;
		double_double rise = exp_parts ( size, 0.0, exponent );

		result = scale_exponent ( rise.high, exponent - 1 );

	}

	return copy_sign ( result, value );

}

float stock::cosh ( float value ) {

	return static_cast < float > ( cosh ( static_cast < double > ( value ) ) );

}

double stock::cosh ( double value ) {

	if ( value != value )
		return double_nan;

	double size = abs ( value );

	if ( size < 0x1p-27 )
		return 1.0;

	if ( size > 711.0 )
		return double_infinity;

	if ( size < 22.0 ) {

		double_double grow;
		double_double shrink;

		hyperbolic_parts ( size, grow, shrink );

		return ( ( grow + shrink ) * 0.5 ).high;

	}

	int32_t exponent = 0;
	double_double rise = exp_parts ( size, 0.0, exponent );

	return scale_exponent ( rise.high, exponent - 1 );

}

float stock::tanh ( float value ) {

	return static_cast < float > ( tanh ( static_cast < double > ( value ) ) );

}

double stock::tanh ( double value ) {

	if ( value != value )
		return double_nan;

	double size = abs ( value );

	if ( size < 0x1p-27 )
		return value;

	if ( size >= 22.0 )
		return copy_sign ( 1.0, value );

	double_double result;

	if ( size < 0.125 ) {

		double z = size * size;
		double_double rise = quick_two_sum ( size, size * z * ( 0x1.5555555555555p-3 + z * ( 0x1.1111111111111p-7 + z * ( 0x1.a01a01a01a01ap-13 + z * ( 0x1.71de3a556c734p-19 + z * ( 0x1.ae64567f544e4p-26 + z * 0x1.6124613a86d09p-33 ) ) ) ) ) );
		double_double spread = quick_two_sum ( 1.0, z * ( 0x1p-1 + z * ( 0x1.5555555555555p-5 + z * ( 0x1.6c16c16c16c17p-10 + z * ( 0x1.a01a01a01a01ap-16 + z * ( 0x1.27e4fb7789f5cp-22 + z * 0x1.1eed8eff8d898p-29 ) ) ) ) ) );

		result = rise / spread;

	} else {

		double_double grow;
		double_double shrink;

		hyperbolic_parts ( size, grow, shrink );
		result = ( grow - shrink ) / ( grow + shrink );

	}

	return copy_sign ( result.high, value );

}