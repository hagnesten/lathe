#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/tables/tables.h"

stock::double_double stock::exp_reduced ( double_double reduced, int32_t steps, int32_t& exponent ) {

	int32_t index = steps & ( TABLES_EXP_STEPS - 1 );
	double table_high = exp_table [ index * 2 ];
	double table_low = exp_table [ index * 2 + 1 ];
	double x = reduced.high;
	double tail = x * x * ( 0x1p-1 + x * ( 0x1.5555555555555p-3 + x * ( 0x1.5555555555555p-5 + x * ( 0x1.1111111111111p-7 + x * 0x1.6c16c16c16c17p-10 ) ) ) );
	double small = reduced.low + tail + x * reduced.low;
	double_double product = two_product ( table_high, x );
	double_double sum = two_sum ( table_high, product.high );

	sum.low += product.low + table_high * small + table_low + table_low * ( x + small );
	exponent = steps >> 7;

	return quick_two_sum ( sum.high, sum.low );

}

stock::double_double stock::exp_parts ( double high, double low, int32_t& exponent ) {

	double whole = round_even ( high * exp_inverse_step );
	double first = high - whole * exp_step_high;
	double second = low - whole * exp_step_low;

	return exp_reduced ( two_sum ( first, second ), static_cast < int32_t > ( whole ), exponent );

}

stock::double_double stock::log_parts ( double value, int32_t& exponent ) {

	uint64_t bits = double_bits ( value );
	int32_t field = static_cast < int32_t > ( bits >> 52 );
	int32_t shift = 0;

	if ( field == 0 ) {

		bits = double_bits ( value * 0x1p54 );
		field = static_cast < int32_t > ( bits >> 52 );
		shift = 54;

	}

	uint64_t part = bits & SCALAR_DOUBLE_PART;
	double fraction = double_from_bits ( part | ( 1023ull << 52 ) );

	exponent = field - 1023 - shift;

	if ( part > 0x6A09E667F3BCCull ) {

		fraction = double_from_bits ( part | ( 1022ull << 52 ) );
		exponent++;

	}

	int32_t index = static_cast < int32_t > ( fraction * 128.0 + 0.5 );
	double center = static_cast < double > ( index ) * 0x1p-7;
	double offset = fraction - center;
	double u = offset / center;
	double_double back = two_product ( u, center );
	double u_low = ( ( offset - back.high ) - back.low ) / center;
	double_double square = two_product ( u, u );
	double tail = u * square.high * ( 0x1.5555555555555p-2 - u * ( 0x1p-2 - u * ( 0x1.999999999999ap-3 - u * ( 0x1.5555555555555p-3 - u * ( 0x1.2492492492492p-3 - u * ( 0x1p-3 - u * ( 0x1.c71c71c71c71cp-4 - u * ( 0x1.999999999999ap-4 - u * 0x1.745d1745d1746p-4 ) ) ) ) ) ) ) );
	double_double series = two_sum ( u, -0.5 * square.high );
	int32_t row = ( index - TABLES_LOG_FIRST ) * 2;

	series.low += u_low - 0.5 * square.low - u * u_low + tail;

	return double_double { log_table [ row ], log_table [ row + 1 ] } + quick_two_sum ( series.high, series.low );

}

stock::double_double stock::log_full ( double value ) {

	int32_t exponent = 0;
	double_double parts = log_parts ( value, exponent );
	double whole = static_cast < double > ( exponent );

	return ( two_product ( whole, ln_two_parts.high ) + whole * ln_two_parts.low ) + parts;

}

float stock::exp ( float value ) {

	return static_cast < float > ( exp ( static_cast < double > ( value ) ) );

}

double stock::exp ( double value ) {

	if ( value != value )
		return double_nan;

	if ( value > 709.8 )
		return double_infinity;

	if ( value < -745.2 )
		return 0.0;

	int32_t exponent = 0;
	double_double result = exp_parts ( value, 0.0, exponent );

	return scale_exponent ( result.high, exponent );

}

float stock::exp2 ( float value ) {

	return static_cast < float > ( exp2 ( static_cast < double > ( value ) ) );

}

double stock::exp2 ( double value ) {

	if ( value != value )
		return double_nan;

	if ( value >= 1024.0 )
		return double_infinity;

	if ( value <= -1075.0 )
		return 0.0;

	double whole = round_even ( value * 128.0 );
	double rest = value - whole * 0x1p-7;
	int32_t exponent = 0;
	double_double result = exp_reduced ( two_product ( rest, ln_two_parts.high ) + rest * ln_two_parts.low, static_cast < int32_t > ( whole ), exponent );

	return scale_exponent ( result.high, exponent );

}

float stock::log ( float value ) {

	return static_cast < float > ( log ( static_cast < double > ( value ) ) );

}

double stock::log ( double value ) {

	if ( value != value || value < 0.0 )
		return double_nan;

	if ( value == 0.0 )
		return -double_infinity;

	if ( value == double_infinity )
		return value;

	return log_full ( value ).high;

}

float stock::log2 ( float value ) {

	return static_cast < float > ( log2 ( static_cast < double > ( value ) ) );

}

double stock::log2 ( double value ) {

	if ( value != value || value < 0.0 )
		return double_nan;

	if ( value == 0.0 )
		return -double_infinity;

	if ( value == double_infinity )
		return value;

	int32_t exponent = 0;
	double_double parts = log_parts ( value, exponent );

	return ( parts * inverse_ln_two_parts + static_cast < double > ( exponent ) ).high;

}

float stock::log10 ( float value ) {

	return static_cast < float > ( log10 ( static_cast < double > ( value ) ) );

}

double stock::log10 ( double value ) {

	if ( value != value || value < 0.0 )
		return double_nan;

	if ( value == 0.0 )
		return -double_infinity;

	if ( value == double_infinity )
		return value;

	int32_t exponent = 0;
	double_double parts = log_parts ( value, exponent );

	return ( parts * inverse_ln_ten_parts + log10_two_parts * static_cast < double > ( exponent ) ).high;

}

float stock::pow ( float base, float power ) {

	return static_cast < float > ( pow ( static_cast < double > ( base ), static_cast < double > ( power ) ) );

}

double stock::pow ( double base, double power ) {

	if ( power == 0.0 || base == 1.0 )
		return 1.0;

	if ( base != base || power != power )
		return double_nan;

	double size = abs ( base );

	if ( is_infinite ( power ) ) {

		if ( size == 1.0 )
			return 1.0;

		return ( size > 1.0 ) == ( power > 0.0 ) ? double_infinity : 0.0;

	}

	bool whole = trunc ( power ) == power;
	bool odd = whole && abs ( power ) < 0x1p53 && ( to_int64 ( power ) & 1 ) != 0;

	if ( base == 0.0 ) {

		if ( power < 0.0 )
			return odd ? copy_sign ( double_infinity, base ) : double_infinity;

		return odd ? base : 0.0;

	}

	if ( is_infinite ( base ) ) {

		if ( base > 0.0 )
			return power < 0.0 ? 0.0 : double_infinity;

		if ( power < 0.0 )
			return odd ? -0.0 : 0.0;

		return odd ? -double_infinity : double_infinity;

	}

	if ( base < 0.0 && !whole )
		return double_nan;

	double sign = base < 0.0 && odd ? -1.0 : 1.0;

	if ( abs ( power ) >= 0x1p64 )
		return ( size > 1.0 ) == ( power > 0.0 ) ? double_infinity : 0.0;

	double_double product = log_full ( size ) * power;

	if ( product.high > 709.8 )
		return sign * double_infinity;

	if ( product.high < -745.2 )
		return sign * 0.0;

	int32_t exponent = 0;
	double_double result = exp_parts ( product.high, product.low, exponent );

	return sign * scale_exponent ( result.high, exponent );

}