#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/tables/tables.h"

uint32_t stock::two_over_pi_word ( int32_t offset ) {

	int32_t index = offset >> 5;
	int32_t shift = offset & 31;

	if ( shift == 0 )
		return two_over_pi_bits [ index ];

	return ( two_over_pi_bits [ index ] << shift ) | ( two_over_pi_bits [ index + 1 ] >> ( 32 - shift ) );

}

uint64_t stock::wide_bits ( const uint32_t* limbs, int32_t position ) {

	int32_t index = position >> 5;
	int32_t shift = position & 31;
	uint64_t low = static_cast < uint64_t > ( limbs [ index ] ) | ( static_cast < uint64_t > ( limbs [ index + 1 ] ) << 32 );
	uint64_t high = limbs [ index + 2 ];

	if ( shift == 0 )
		return low;

	return ( low >> shift ) | ( high << ( 64 - shift ) );

}

int32_t stock::reduce_huge ( double size, double_double& reduced ) {

	uint64_t bits = double_bits ( size );
	int32_t exponent = static_cast < int32_t > ( bits >> 52 ) - 1075;
	uint64_t part = ( bits & SCALAR_DOUBLE_PART ) | ( 1ull << 52 );
	int32_t first = exponent - 1 > 1 ? exponent - 1 : 1;
	int32_t point = first + 191 - exponent;
	uint64_t halves [ 2 ] = { part & 0xFFFFFFFFull, part >> 32 };
	uint32_t product [ 10 ] = { };

	for ( int32_t i = 0; i < 6; i++ ) {

		uint64_t word = two_over_pi_word ( first - 1 + 32 * ( 5 - i ) );
		uint64_t carry = 0;

		for ( int32_t k = 0; k < 2; k++ ) {

			uint64_t sum = word * halves [ k ] + product [ i + k ] + carry;

			product [ i + k ] = static_cast < uint32_t > ( sum );
			carry = sum >> 32;

		}

		for ( int32_t k = i + 2; carry != 0 && k < 10; k++ ) {

			uint64_t sum = static_cast < uint64_t > ( product [ k ] ) + carry;

			product [ k ] = static_cast < uint32_t > ( sum );
			carry = sum >> 32;

		}

	}

	int32_t quarter = static_cast < int32_t > ( wide_bits ( product, point ) & 3 );
	uint64_t top = wide_bits ( product, point - 64 );
	uint64_t bottom = wide_bits ( product, point - 128 );
	bool negative = ( top >> 63 ) != 0;

	if ( negative ) {

		quarter = ( quarter + 1 ) & 3;
		bottom = ~bottom + 1;
		top = ~top + ( bottom == 0 ? 1 : 0 );

	}

	int32_t lead = 0;

	if ( top == 0 ) {

		top = bottom;
		bottom = 0;
		lead = 64;

	}

	if ( top == 0 ) {

		reduced = { 0.0, 0.0 };

		return quarter;

	}

	int32_t shift = __builtin_clzll ( top );

	if ( shift > 0 ) {

		top = ( top << shift ) | ( bottom >> ( 64 - shift ) );
		bottom <<= shift;

	}

	lead += shift;

	double high = scale_exponent ( static_cast < double > ( top >> 11 ), -53 - lead );
	double low = scale_exponent ( static_cast < double > ( ( ( top & 0x7FFull ) << 42 ) | ( bottom >> 22 ) ), -106 - lead );

	reduced = quick_two_sum ( high, low ) * half_pi_parts;

	if ( negative )
		reduced = -reduced;

	return quarter;

}

int32_t stock::reduce_quarter_turns ( double size, double_double& reduced ) {

	if ( size <= 0x1.921fb54442d18p-1 ) {

		reduced = { size, 0.0 };

		return 0;

	}

	if ( size >= 0x1p20 )
		return reduce_huge ( size, reduced );

	double whole = round_even ( size * two_over_pi );
	double first = size - whole * half_pi_first;

	reduced = two_sum ( first, -whole * half_pi_second );
	reduced = reduced - whole * half_pi_third;
	reduced = reduced - whole * half_pi_fourth;

	return static_cast < int32_t > ( whole ) & 3;

}

stock::double_double stock::sin_kernel ( double_double reduced ) {

	double x = reduced.high;
	double z = x * x;
	double tail = x * z * ( -0x1.5555555555555p-3 + z * ( 0x1.1111111111111p-7 + z * ( -0x1.a01a01a01a01ap-13 + z * ( 0x1.71de3a556c734p-19 + z * ( -0x1.ae64567f544e4p-26 + z * ( 0x1.6124613a86d09p-33 + z * ( -0x1.ae7f3e733b81fp-41 + z * ( 0x1.952c77030ad4ap-49 + z * -0x1.2f49b46814157p-57 ) ) ) ) ) ) ) );

	return quick_two_sum ( x, tail + reduced.low * ( 1.0 - 0.5 * z ) );

}

stock::double_double stock::cos_kernel ( double_double reduced ) {

	double x = reduced.high;
	double_double square = two_product ( x, x );

	square.low += 2.0 * x * reduced.low;

	double z = square.high;
	double tail = z * z * ( 0x1.5555555555555p-5 + z * ( -0x1.6c16c16c16c17p-10 + z * ( 0x1.a01a01a01a01ap-16 + z * ( -0x1.27e4fb7789f5cp-22 + z * ( 0x1.1eed8eff8d898p-29 + z * ( -0x1.93974a8c07c9dp-37 + z * ( 0x1.ae7f3e733b81fp-45 + z * ( -0x1.6827863b97d97p-53 + z * 0x1.e542ba4020225p-62 ) ) ) ) ) ) ) );
	double_double sum = two_sum ( 1.0, -0.5 * z );

	sum.low += tail - 0.5 * square.low;

	return quick_two_sum ( sum.high, sum.low );

}

float stock::sin ( float value ) {

	return static_cast < float > ( sin ( static_cast < double > ( value ) ) );

}

double stock::sin ( double value ) {

	if ( !is_finite ( value ) )
		return double_nan;

	double size = abs ( value );

	if ( size < 0x1p-26 )
		return value;

	double_double reduced;
	int32_t quarter = reduce_quarter_turns ( size, reduced );
	double_double result = ( quarter & 1 ) != 0 ? cos_kernel ( reduced ) : sin_kernel ( reduced );

	if ( ( quarter & 2 ) != 0 )
		result = -result;

	return is_negative ( value ) ? -result.high : result.high;

}

float stock::cos ( float value ) {

	return static_cast < float > ( cos ( static_cast < double > ( value ) ) );

}

double stock::cos ( double value ) {

	if ( !is_finite ( value ) )
		return double_nan;

	double_double reduced;
	int32_t quarter = reduce_quarter_turns ( abs ( value ), reduced );
	double_double result = ( quarter & 1 ) != 0 ? sin_kernel ( reduced ) : cos_kernel ( reduced );

	if ( quarter == 1 || quarter == 2 )
		result = -result;

	return result.high;

}

void stock::sin_cos ( float value, float& sine, float& cosine ) {

	double wide_sine = 0.0;
	double wide_cosine = 0.0;

	sin_cos ( static_cast < double > ( value ), wide_sine, wide_cosine );
	sine = static_cast < float > ( wide_sine );
	cosine = static_cast < float > ( wide_cosine );

}

void stock::sin_cos ( double value, double& sine, double& cosine ) {

	if ( !is_finite ( value ) ) {

		sine = double_nan;
		cosine = double_nan;

		return;

	}

	double size = abs ( value );

	if ( size < 0x1p-27 ) {

		sine = value;
		cosine = 1.0;

		return;

	}

	double_double reduced;
	int32_t quarter = reduce_quarter_turns ( size, reduced );
	double_double rising = sin_kernel ( reduced );
	double_double falling = cos_kernel ( reduced );
	double_double up = ( quarter & 1 ) != 0 ? falling : rising;
	double_double across = ( quarter & 1 ) != 0 ? rising : falling;

	if ( ( quarter & 2 ) != 0 )
		up = -up;

	if ( quarter == 1 || quarter == 2 )
		across = -across;

	sine = is_negative ( value ) ? -up.high : up.high;
	cosine = across.high;

}

float stock::tan ( float value ) {

	return static_cast < float > ( tan ( static_cast < double > ( value ) ) );

}

double stock::tan ( double value ) {

	if ( !is_finite ( value ) )
		return double_nan;

	double size = abs ( value );

	if ( size < 0x1p-27 )
		return value;

	double_double reduced;
	int32_t quarter = reduce_quarter_turns ( size, reduced );
	double_double rising = sin_kernel ( reduced );
	double_double falling = cos_kernel ( reduced );
	double_double result = ( quarter & 1 ) != 0 ? -( falling / rising ) : rising / falling;

	return is_negative ( value ) ? -result.high : result.high;

}