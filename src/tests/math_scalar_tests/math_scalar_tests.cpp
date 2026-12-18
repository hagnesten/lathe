#include "tests/math_scalar_tests/math_scalar_tests.h"
#include "tests/math_tools/math_tools.h"
#include "stock/math/scalar/scalar.h"

int64_t tests::math_rounded_parts ( uint64_t part, int32_t exponent, bool negative, int32_t mode ) {

	uint64_t whole = part;
	bool some = false;
	int32_t order = -1;

	if ( exponent >= 0 ) {

		whole = part << exponent;

	} else if ( exponent <= -64 ) {

		whole = 0;
		some = part != 0;

	} else {

		uint64_t rest = part & ( ( 1ull << -exponent ) - 1ull );
		uint64_t half = 1ull << ( -exponent - 1 );

		whole = part >> -exponent;
		some = rest != 0;
		order = rest > half ? 1 : rest == half ? 0 : -1;

	}

	int64_t size = static_cast < int64_t > ( whole );

	if ( mode == MATH_SCALAR_FLOOR && negative && some )
		size++;

	if ( mode == MATH_SCALAR_CEIL && !negative && some )
		size++;

	if ( mode == MATH_SCALAR_ROUND && order >= 0 )
		size++;

	if ( mode == MATH_SCALAR_EVEN && ( order > 0 || ( order == 0 && ( whole & 1 ) != 0 ) ) )
		size++;

	return negative ? -size : size;

}

uint64_t tests::math_shift_rest ( uint64_t value, int32_t shift, uint64_t divisor, uint64_t& parity ) {

	uint64_t rest = value % divisor;

	parity = ( value / divisor ) & 1;

	for ( int32_t i = 0; i < shift; i++ ) {

		rest <<= 1;
		parity = rest >= divisor ? 1 : 0;

		if ( rest >= divisor )
			rest -= divisor;

	}

	return rest;

}

void tests::scalar_signs_and_classes_read_the_bits ( check& report ) {

	float float_zero = 0.0f;
	double double_zero = 0.0;

	report.expect ( stock::is_nan ( stock::float_nan ) && stock::is_nan ( stock::double_nan ) && !stock::is_nan ( 1.0f ) && !stock::is_nan ( stock::double_infinity ), "is_nan sees only NaN" );
	report.expect ( stock::is_finite ( stock::float_most ) && !stock::is_finite ( stock::float_infinity ) && !stock::is_finite ( stock::float_nan ) && stock::is_finite ( 0.0 ) && !stock::is_finite ( -stock::double_infinity ), "is_finite rejects infinities and NaN" );
	report.expect ( stock::is_infinite ( -stock::float_infinity ) && stock::is_infinite ( stock::double_infinity ) && !stock::is_infinite ( stock::double_nan ) && !stock::is_infinite ( stock::float_most ), "is_infinite sees both infinities" );
	report.expect ( stock::is_negative ( -float_zero ) && !stock::is_negative ( float_zero ) && stock::is_negative ( -double_zero ) && stock::is_negative ( -1.0 ), "is_negative reads the sign of zero" );
	math_same_float ( report, stock::abs ( -float_zero ), 0.0f, "abs clears the sign of zero" );
	math_same_double ( report, stock::abs ( -3.5 ), 3.5, "abs of a negative double" );
	report.same ( stock::float_bits ( stock::abs ( stock::float_from_bits ( 0xFFC00001u ) ) ), 0x7FC00001u, "abs clears the sign of a NaN and keeps its bits" );
	report.same ( stock::abs ( LATHE_INT32_LEAST ), LATHE_INT32_LEAST, "abs of the least int32 wraps to itself" );
	report.same ( stock::abs ( static_cast < int64_t > ( -9 ) ), 9, "abs of a negative int64" );
	math_same_float ( report, stock::copy_sign ( 3.0f, -float_zero ), -3.0f, "copy_sign takes the sign of a negative zero" );
	math_same_double ( report, stock::copy_sign ( -stock::double_infinity, 1.0 ), stock::double_infinity, "copy_sign on infinity" );
	math_same_float ( report, stock::sign ( -2.5f ), -1.0f, "sign of a negative" );
	math_same_float ( report, stock::sign ( 7.0f ), 1.0f, "sign of a positive" );
	math_same_double ( report, stock::sign ( -double_zero ), -double_zero, "sign keeps a negative zero" );
	report.expect ( stock::is_nan ( stock::sign ( stock::float_nan ) ), "sign of NaN is NaN" );
	report.same ( stock::sign ( -40 ) + stock::sign ( 0 ) * 10 + stock::sign ( 9 ) * 100, 99, "sign of whole numbers" );
	math_same_double ( report, stock::sqrt ( 2.0 ), stock::double_from_bits ( 0x3FF6A09E667F3BCDull ), "square root of two is correctly rounded" );
	math_same_float ( report, stock::sqrt ( 2.0f ), stock::float_from_bits ( 0x3FB504F3u ), "float square root of two is correctly rounded" );
	report.expect ( stock::is_nan ( stock::sqrt ( -1.0 ) ) && stock::is_negative ( stock::sqrt ( -double_zero ) ), "square root of a negative is NaN and of -0 is -0" );
	report.same ( stock::float_bits ( stock::pi_float ), 0x40490FDBu, "float pi" );
	report.same ( static_cast < int64_t > ( stock::double_bits ( stock::pi ) ), 0x400921FB54442D18ll, "double pi" );
	report.same ( static_cast < int64_t > ( stock::double_bits ( stock::double_most ) ), 0x7FEFFFFFFFFFFFFFll, "largest double" );
	report.same ( static_cast < int64_t > ( stock::double_bits ( stock::double_least ) ), 0x0010000000000000ll, "smallest normal double" );
	report.same ( stock::float_bits ( stock::float_most ), 0x7F7FFFFFu, "largest float" );
	report.same ( stock::float_bits ( stock::float_least ), 0x00800000u, "smallest normal float" );
	report.expect ( 1.0f + stock::float_epsilon != 1.0f && 1.0f + stock::float_epsilon * 0.5f == 1.0f, "float epsilon is the step above one" );
	report.expect ( 1.0 + stock::double_epsilon != 1.0 && 1.0 + stock::double_epsilon * 0.5 == 1.0, "double epsilon is the step above one" );
	report.close ( stock::degrees ( stock::pi ), 180.0, 1e-13, "pi radians is 180 degrees" );
	report.close ( stock::radians ( 90.0f ), stock::half_pi, 1e-6, "90 degrees is half pi" );

}

void tests::scalar_rounding_matches_whole_number_arithmetic ( check& report ) {

	math_random random;
	int32_t wrong = 0;

	for ( int32_t i = 0; i < 20000 && wrong == 0; i++ ) {

		float value = random.any_float ( -4, 26 );
		uint32_t bits = stock::float_bits ( value );
		uint64_t part = ( bits & SCALAR_FLOAT_PART ) | ( 1u << 23 );
		int32_t exponent = static_cast < int32_t > ( ( bits >> 23 ) & 0xFF ) - 150;
		bool negative = ( bits >> 31 ) != 0;
		float got [ 5 ] = { stock::trunc ( value ), stock::floor ( value ), stock::ceil ( value ), stock::round ( value ), stock::round_even ( value ) };

		for ( int32_t mode = 0; mode < 5; mode++ ) {

			int64_t whole = math_rounded_parts ( part, exponent, negative, mode );
			float wanted = whole == 0 ? stock::copy_sign ( 0.0f, value ) : static_cast < float > ( whole );

			if ( !math_same_float ( report, got [ mode ], wanted, "float rounding differs from whole-number arithmetic" ) )
				wrong++;

		}

	}

	for ( int32_t i = 0; i < 20000 && wrong == 0; i++ ) {

		double value = random.any_double ( -4, 56 );
		uint64_t bits = stock::double_bits ( value );
		uint64_t part = ( bits & SCALAR_DOUBLE_PART ) | ( 1ull << 52 );
		int32_t exponent = static_cast < int32_t > ( ( bits >> 52 ) & 0x7FF ) - 1075;
		bool negative = ( bits >> 63 ) != 0;
		double got [ 5 ] = { stock::trunc ( value ), stock::floor ( value ), stock::ceil ( value ), stock::round ( value ), stock::round_even ( value ) };

		for ( int32_t mode = 0; mode < 5; mode++ ) {

			int64_t whole = math_rounded_parts ( part, exponent, negative, mode );
			double wanted = whole == 0 ? stock::copy_sign ( 0.0, value ) : static_cast < double > ( whole );

			if ( !math_same_double ( report, got [ mode ], wanted, "double rounding differs from whole-number arithmetic" ) )
				wrong++;

		}

	}

}

void tests::scalar_rounding_handles_halves_zeros_and_huge_values ( check& report ) {

	float float_zero = 0.0f;
	double double_zero = 0.0;

	math_same_float ( report, stock::floor ( -float_zero ), -float_zero, "floor keeps a negative zero" );
	math_same_float ( report, stock::ceil ( -0.5f ), -float_zero, "ceil of -0.5 is a negative zero" );
	math_same_float ( report, stock::trunc ( -0.9f ), -float_zero, "trunc of -0.9 is a negative zero" );
	math_same_float ( report, stock::round ( -0.4f ), -float_zero, "round of -0.4 is a negative zero" );
	math_same_float ( report, stock::floor ( 0.5f ), 0.0f, "floor of 0.5 is a positive zero" );
	math_same_float ( report, stock::floor ( -0.5f ), -1.0f, "floor of -0.5" );
	math_same_float ( report, stock::ceil ( 0.5f ), 1.0f, "ceil of 0.5" );
	math_same_float ( report, stock::round ( 0.5f ), 1.0f, "round takes a half away from zero" );
	math_same_float ( report, stock::round ( -0.5f ), -1.0f, "round takes a negative half away from zero" );
	math_same_float ( report, stock::round ( 2.5f ), 3.0f, "round of 2.5" );
	math_same_float ( report, stock::round ( 0.49999997f ), 0.0f, "round of the float just below a half" );
	math_same_float ( report, stock::round_even ( 0.5f ), 0.0f, "round_even of 0.5" );
	math_same_float ( report, stock::round_even ( 1.5f ), 2.0f, "round_even of 1.5" );
	math_same_float ( report, stock::round_even ( 2.5f ), 2.0f, "round_even of 2.5" );
	math_same_float ( report, stock::round_even ( -2.5f ), -2.0f, "round_even of -2.5" );
	math_same_float ( report, stock::round_even ( -3.5f ), -4.0f, "round_even of -3.5" );
	math_same_float ( report, stock::round_even ( -0.5f ), -float_zero, "round_even of -0.5 is a negative zero" );
	math_same_float ( report, stock::round_even ( 2.5000002f ), 3.0f, "round_even just above a half" );
	math_same_float ( report, stock::floor ( 8388607.5f ), 8388607.0f, "floor of the largest float with a half" );
	math_same_float ( report, stock::round ( 8388607.5f ), 8388608.0f, "round of the largest float with a half" );
	math_same_float ( report, stock::floor ( -8388607.5f ), -8388608.0f, "floor of the least float with a half" );
	math_same_float ( report, stock::ceil ( stock::float_most ), stock::float_most, "ceil of the largest float" );
	math_same_float ( report, stock::trunc ( -stock::float_infinity ), -stock::float_infinity, "trunc of negative infinity" );
	math_same_float ( report, stock::round_even ( stock::float_infinity ), stock::float_infinity, "round_even of infinity" );
	report.expect ( stock::is_nan ( stock::floor ( stock::float_nan ) ) && stock::is_nan ( stock::ceil ( stock::float_nan ) ) && stock::is_nan ( stock::trunc ( stock::float_nan ) ) && stock::is_nan ( stock::round ( stock::float_nan ) ) && stock::is_nan ( stock::round_even ( stock::float_nan ) ), "float rounding keeps NaN" );
	math_same_float ( report, stock::floor ( 1e-45f ), 0.0f, "floor of the smallest float" );
	math_same_float ( report, stock::ceil ( 1e-45f ), 1.0f, "ceil of the smallest float" );
	math_same_float ( report, stock::floor ( -1e-45f ), -1.0f, "floor of the smallest negative float" );
	math_same_double ( report, stock::floor ( -double_zero ), -double_zero, "double floor keeps a negative zero" );
	math_same_double ( report, stock::ceil ( -0.5 ), -double_zero, "double ceil of -0.5 is a negative zero" );
	math_same_double ( report, stock::round ( 0.49999999999999994 ), 0.0, "round of the double just below a half" );
	math_same_double ( report, stock::round ( 0.5 ), 1.0, "double round takes a half away from zero" );
	math_same_double ( report, stock::round ( -2.5 ), -3.0, "double round of -2.5" );
	math_same_double ( report, stock::round_even ( 2.5 ), 2.0, "double round_even of 2.5" );
	math_same_double ( report, stock::round_even ( 3.5 ), 4.0, "double round_even of 3.5" );
	math_same_double ( report, stock::round_even ( -0.5 ), -double_zero, "double round_even of -0.5 is a negative zero" );
	math_same_double ( report, stock::round ( 4503599627370495.5 ), 4503599627370496.0, "round of the largest double with a half" );
	math_same_double ( report, stock::round_even ( 4503599627370495.5 ), 4503599627370496.0, "round_even of the largest double with a half" );
	math_same_double ( report, stock::round_even ( 4503599627370494.5 ), 4503599627370494.0, "round_even of the second largest double with a half" );
	math_same_double ( report, stock::floor ( -4503599627370495.5 ), -4503599627370496.0, "floor of the least double with a half" );
	math_same_double ( report, stock::trunc ( 1e300 ), 1e300, "trunc of a huge double" );
	math_same_double ( report, stock::floor ( stock::double_infinity ), stock::double_infinity, "floor of infinity" );
	report.expect ( stock::is_nan ( stock::floor ( stock::double_nan ) ) && stock::is_nan ( stock::ceil ( stock::double_nan ) ) && stock::is_nan ( stock::trunc ( stock::double_nan ) ) && stock::is_nan ( stock::round ( stock::double_nan ) ) && stock::is_nan ( stock::round_even ( stock::double_nan ) ), "double rounding keeps NaN" );
	math_same_float ( report, stock::fraction ( 1.25f ), 0.25f, "fraction of 1.25" );
	math_same_float ( report, stock::fraction ( -0.25f ), 0.75f, "fraction of -0.25" );
	report.expect ( stock::fraction ( -1e-30f ) < 1.0f && stock::fraction ( -1e-300 ) < 1.0, "fraction stays below one" );
	math_same_double ( report, stock::fraction ( 7.0 ), 0.0, "fraction of a whole number" );

}

void tests::scalar_min_max_and_clamp_order_zeros_and_skip_nan ( check& report ) {

	float float_zero = 0.0f;
	double double_zero = 0.0;

	math_same_float ( report, stock::min ( 2.0f, -3.0f ), -3.0f, "min of two floats" );
	math_same_float ( report, stock::max ( 2.0f, -3.0f ), 2.0f, "max of two floats" );
	math_same_float ( report, stock::min ( float_zero, -float_zero ), -float_zero, "min orders -0 below +0" );
	math_same_float ( report, stock::min ( -float_zero, float_zero ), -float_zero, "min orders -0 below +0 either way round" );
	math_same_float ( report, stock::max ( -float_zero, float_zero ), float_zero, "max orders +0 above -0" );
	math_same_float ( report, stock::max ( float_zero, -float_zero ), float_zero, "max orders +0 above -0 either way round" );
	math_same_float ( report, stock::min ( stock::float_nan, 1.0f ), 1.0f, "min skips a NaN on the left" );
	math_same_float ( report, stock::min ( 1.0f, stock::float_nan ), 1.0f, "min skips a NaN on the right" );
	math_same_float ( report, stock::max ( stock::float_nan, 1.0f ), 1.0f, "max skips a NaN on the left" );
	math_same_float ( report, stock::max ( 1.0f, stock::float_nan ), 1.0f, "max skips a NaN on the right" );
	report.expect ( stock::is_nan ( stock::min ( stock::float_nan, stock::float_nan ) ) && stock::is_nan ( stock::max ( stock::double_nan, stock::double_nan ) ), "two NaN give NaN" );
	math_same_float ( report, stock::min ( -stock::float_infinity, stock::float_most ), -stock::float_infinity, "min with negative infinity" );
	math_same_double ( report, stock::min ( double_zero, -double_zero ), -double_zero, "double min orders -0 below +0" );
	math_same_double ( report, stock::max ( -double_zero, double_zero ), double_zero, "double max orders +0 above -0" );
	math_same_double ( report, stock::min ( stock::double_nan, -4.0 ), -4.0, "double min skips NaN" );
	math_same_double ( report, stock::max ( 9.0, stock::double_nan ), 9.0, "double max skips NaN" );
	math_same_float ( report, stock::clamp ( 5.0f, 0.0f, 1.0f ), 1.0f, "clamp from above" );
	math_same_float ( report, stock::clamp ( -5.0f, 0.0f, 1.0f ), 0.0f, "clamp from below" );
	math_same_float ( report, stock::clamp ( 0.25f, 0.0f, 1.0f ), 0.25f, "clamp leaves a value inside" );
	math_same_float ( report, stock::clamp ( stock::float_nan, 2.0f, 3.0f ), 2.0f, "clamp turns NaN into the least value" );
	math_same_double ( report, stock::clamp ( stock::double_infinity, -1.0, 1.0 ), 1.0, "clamp of infinity" );
	math_same_double ( report, stock::saturate ( -0.5 ), 0.0, "saturate from below" );
	math_same_float ( report, stock::saturate ( 1.5f ), 1.0f, "saturate from above" );
	report.same ( stock::min ( 3, 4 ) + stock::max ( 3, 4 ) * 10 + stock::clamp ( 9, 0, 5 ) * 100, 543, "whole numbers still use the general forms" );

}

void tests::scalar_lerp_remap_and_steps ( check& report ) {

	math_random random;
	bool held = true;
	bool rising = true;
	float before = 0.0f;

	math_same_float ( report, stock::lerp ( 2.0f, 10.0f, 0.25f ), 4.0f, "lerp a quarter of the way" );
	math_same_double ( report, stock::lerp ( 2.0, 10.0, 1.5 ), 14.0, "lerp past the end" );
	math_same_float ( report, stock::inverse_lerp ( 2.0f, 10.0f, 4.0f ), 0.25f, "inverse_lerp finds the amount" );
	math_same_float ( report, stock::inverse_lerp ( 3.0f, 3.0f, 9.0f ), 0.0f, "inverse_lerp of an empty range is zero" );
	math_same_double ( report, stock::inverse_lerp ( 10.0, 20.0, 5.0 ), -0.5, "inverse_lerp before the start" );
	math_same_float ( report, stock::remap ( 5.0f, 0.0f, 10.0f, 100.0f, 200.0f ), 150.0f, "remap between ranges" );
	math_same_double ( report, stock::remap ( 0.25, 0.0, 1.0, 8.0, 0.0 ), 6.0, "remap onto a falling range" );
	math_same_float ( report, stock::step ( 2.0f, 1.9f ), 0.0f, "step below the edge" );
	math_same_float ( report, stock::step ( 2.0f, 2.0f ), 1.0f, "step at the edge" );
	math_same_double ( report, stock::step ( 2.0, 7.0 ), 1.0, "step above the edge" );
	math_same_float ( report, stock::smoothstep ( 0.0f, 1.0f, 0.5f ), 0.5f, "smoothstep at the middle" );
	math_same_float ( report, stock::smoothstep ( 0.0f, 1.0f, -3.0f ), 0.0f, "smoothstep below the range" );
	math_same_float ( report, stock::smoothstep ( 0.0f, 1.0f, 3.0f ), 1.0f, "smoothstep above the range" );
	math_same_double ( report, stock::smoothstep ( 2.0, 4.0, 2.5 ), 0.15625, "smoothstep a quarter of the way" );
	math_same_double ( report, stock::smoothstep ( 4.0, 2.0, 2.5 ), 0.84375, "smoothstep over a falling range" );
	math_same_float ( report, stock::smoothstep ( 1.0f, 1.0f, 0.5f ), 0.0f, "smoothstep of an empty range is a step, below" );
	math_same_float ( report, stock::smoothstep ( 1.0f, 1.0f, 1.5f ), 1.0f, "smoothstep of an empty range is a step, above" );

	for ( int32_t i = 0; i < 2000; i++ ) {

		float from = random.any_float ( -20, 20 );
		float to = random.any_float ( -20, 20 );
		float amount = static_cast < float > ( random.unit ( ) );

		held = held && stock::float_bits ( stock::lerp ( from, to, 0.0f ) ) == stock::float_bits ( from ) && stock::float_bits ( stock::lerp ( from, from, amount ) ) == stock::float_bits ( from );

	}

	report.expect ( held, "lerp gives the start exactly at zero and for equal ends" );

	for ( int32_t i = 0; i <= 1000; i++ ) {

		float now = stock::smoothstep ( 0.0f, 1.0f, static_cast < float > ( i ) / 1000.0f );

		rising = rising && now >= before && now <= 1.0f;
		before = now;

	}

	report.expect ( rising, "smoothstep never falls and never passes one" );

}

void tests::scalar_fmod_is_exact ( check& report ) {

	math_random random;
	float float_zero = 0.0f;
	double double_zero = 0.0;
	uint64_t parity = 0;
	int32_t wrong = 0;

	math_same_double ( report, stock::fmod ( 5.5, 2.0 ), 1.5, "fmod of positives" );
	math_same_double ( report, stock::fmod ( -5.5, 2.0 ), -1.5, "fmod takes the sign of the value" );
	math_same_double ( report, stock::fmod ( 5.5, -2.0 ), 1.5, "fmod ignores the sign of the divisor" );
	math_same_double ( report, stock::fmod ( 6.0, 3.0 ), 0.0, "an exact multiple gives +0" );
	math_same_double ( report, stock::fmod ( -6.0, 3.0 ), -double_zero, "a negative exact multiple gives -0" );
	math_same_double ( report, stock::fmod ( -double_zero, 3.0 ), -double_zero, "fmod keeps a negative zero" );
	math_same_double ( report, stock::fmod ( 2.5, stock::double_infinity ), 2.5, "fmod by infinity gives the value" );
	math_same_double ( report, stock::fmod ( 1.0, 3.0 ), 1.0, "fmod of a smaller value gives the value" );
	report.expect ( stock::is_nan ( stock::fmod ( 1.0, 0.0 ) ) && stock::is_nan ( stock::fmod ( stock::double_infinity, 2.0 ) ) && stock::is_nan ( stock::fmod ( stock::double_nan, 2.0 ) ) && stock::is_nan ( stock::fmod ( 2.0, stock::double_nan ) ), "fmod by zero, of infinity or with NaN is NaN" );
	math_same_double ( report, stock::fmod ( stock::double_most, 3.0 ), static_cast < double > ( math_shift_rest ( 9007199254740991ull, 971, 3, parity ) ), "fmod of the largest double by three" );
	math_same_double ( report, stock::fmod ( stock::double_most, stock::double_from_bits ( 3 ) ), stock::double_from_bits ( math_shift_rest ( 9007199254740991ull, 2045, 3, parity ) ), "fmod of the largest double by a tiny one" );
	math_same_float ( report, stock::fmod ( 5.5f, 2.0f ), 1.5f, "float fmod of positives" );
	math_same_float ( report, stock::fmod ( -7.25f, 0.5f ), -0.25f, "float fmod takes the sign of the value" );
	math_same_float ( report, stock::fmod ( -6.0f, 3.0f ), -float_zero, "a negative exact float multiple gives -0" );
	math_same_float ( report, stock::fmod ( stock::float_most, stock::float_from_bits ( 3 ) ), stock::float_from_bits ( static_cast < uint32_t > ( math_shift_rest ( 16777215ull, 253, 3, parity ) ) ), "fmod of the largest float by a tiny one" );
	report.expect ( stock::is_nan ( stock::fmod ( 1.0f, 0.0f ) ) && stock::is_nan ( stock::fmod ( stock::float_infinity, 2.0f ) ) && stock::is_nan ( stock::fmod ( stock::float_nan, 2.0f ) ) && stock::is_nan ( stock::fmod ( 2.0f, stock::float_nan ) ), "float fmod by zero, of infinity or with NaN is NaN" );

	for ( int32_t i = 0; i < 6000 && wrong == 0; i++ ) {

		uint64_t value_part = random.next ( ) >> 11;
		uint64_t divisor_part = 1 + ( random.next ( ) >> random.between ( 11, 63 ) );
		int32_t low = random.between ( -1074, 880 );
		int32_t shift = i % 3 == 0 ? 0 : random.between ( 0, 90 );
		double value = stock::scale_exponent ( static_cast < double > ( value_part ), low + shift );
		double divisor = stock::scale_exponent ( static_cast < double > ( divisor_part ), low );
		double wanted = stock::scale_exponent ( static_cast < double > ( math_shift_rest ( value_part, shift, divisor_part, parity ) ), low );

		if ( i % 2 == 1 ) {

			value = -value;
			wanted = -wanted;

		}

		if ( !math_same_double ( report, stock::fmod ( value, i % 5 == 0 ? -divisor : divisor ), wanted, "fmod differs from shift and subtract" ) )
			wrong++;

	}

	for ( int32_t i = 0; i < 6000 && wrong == 0; i++ ) {

		uint64_t value_part = random.next ( ) >> 40;
		uint64_t divisor_part = 1 + ( random.next ( ) >> random.between ( 40, 63 ) );
		int32_t low = random.between ( -149, 40 );
		int32_t shift = i % 3 == 0 ? 0 : random.between ( 0, 60 );
		float value = stock::scale_exponent ( static_cast < float > ( value_part ), low + shift );
		float divisor = stock::scale_exponent ( static_cast < float > ( divisor_part ), low );
		float wanted = stock::scale_exponent ( static_cast < float > ( math_shift_rest ( value_part, shift, divisor_part, parity ) ), low );

		if ( i % 2 == 1 ) {

			value = -value;
			wanted = -wanted;

		}

		if ( !math_same_float ( report, stock::fmod ( value, i % 5 == 0 ? -divisor : divisor ), wanted, "float fmod differs from shift and subtract" ) )
			wrong++;

	}

}

void tests::scalar_remainder_rounds_the_quotient_to_even ( check& report ) {

	math_random random;
	float float_zero = 0.0f;
	double double_zero = 0.0;
	int32_t wrong = 0;

	math_same_double ( report, stock::remainder ( 5.0, 2.0 ), 1.0, "2.5 rounds down to the even 2" );
	math_same_double ( report, stock::remainder ( 7.0, 2.0 ), -1.0, "3.5 rounds up to the even 4" );
	math_same_double ( report, stock::remainder ( -7.0, 2.0 ), 1.0, "-3.5 rounds to the even -4" );
	math_same_double ( report, stock::remainder ( 3.0, 2.0 ), -1.0, "1.5 rounds up to 2" );
	math_same_double ( report, stock::remainder ( 1.0, 2.0 ), 1.0, "0.5 rounds down to 0" );
	math_same_double ( report, stock::remainder ( 5.5, 2.0 ), -0.5, "2.75 rounds to 3" );
	math_same_double ( report, stock::remainder ( 5.5, -2.0 ), -0.5, "the sign of the divisor does not matter" );
	math_same_double ( report, stock::remainder ( 6.0, 3.0 ), 0.0, "an exact multiple gives +0" );
	math_same_double ( report, stock::remainder ( -6.0, 3.0 ), -double_zero, "a negative exact multiple gives -0" );
	math_same_double ( report, stock::remainder ( -2.5, stock::double_infinity ), -2.5, "remainder by infinity gives the value" );
	math_same_double ( report, stock::remainder ( stock::double_most, stock::double_most ), 0.0, "remainder of the largest double by itself" );
	math_same_double ( report, stock::remainder ( 1.5e308, stock::double_most ), 1.5e308 - stock::double_most, "remainder near the top of the range" );
	report.expect ( stock::is_nan ( stock::remainder ( 1.0, 0.0 ) ) && stock::is_nan ( stock::remainder ( stock::double_infinity, 1.0 ) ) && stock::is_nan ( stock::remainder ( stock::double_nan, 1.0 ) ) && stock::is_nan ( stock::remainder ( 1.0, stock::double_nan ) ), "remainder by zero, of infinity or with NaN is NaN" );
	math_same_float ( report, stock::remainder ( 5.0f, 2.0f ), 1.0f, "float 2.5 rounds down to the even 2" );
	math_same_float ( report, stock::remainder ( 7.0f, 2.0f ), -1.0f, "float 3.5 rounds up to the even 4" );
	math_same_float ( report, stock::remainder ( -6.0f, 3.0f ), -float_zero, "a negative exact float multiple gives -0" );
	report.expect ( stock::is_nan ( stock::remainder ( 1.0f, 0.0f ) ) && stock::is_nan ( stock::remainder ( stock::float_infinity, 1.0f ) ), "float remainder by zero or of infinity is NaN" );

	for ( int32_t i = 0; i < 6000 && wrong == 0; i++ ) {

		uint64_t parity = 0;
		uint64_t value_part = random.next ( ) >> 11;
		uint64_t divisor_part = 1 + ( random.next ( ) >> random.between ( 11, 63 ) );
		int32_t low = random.between ( -1074, 880 );
		int32_t shift = i % 3 == 0 ? 0 : random.between ( 0, 90 );
		uint64_t rest = math_shift_rest ( value_part, shift, divisor_part, parity );
		bool up = rest * 2 > divisor_part || ( rest * 2 == divisor_part && parity != 0 );
		double value = stock::scale_exponent ( static_cast < double > ( value_part ), low + shift );
		double divisor = stock::scale_exponent ( static_cast < double > ( divisor_part ), low );
		double wanted = stock::scale_exponent ( static_cast < double > ( up ? divisor_part - rest : rest ), low );

		if ( up )
			wanted = -wanted;

		if ( i % 2 == 1 ) {

			value = -value;
			wanted = -wanted;

		}

		if ( !math_same_double ( report, stock::remainder ( value, divisor ), wanted, "remainder differs from shift and subtract" ) )
			wrong++;

	}

	for ( int32_t i = 0; i < 6000 && wrong == 0; i++ ) {

		uint64_t parity = 0;
		uint64_t value_part = random.next ( ) >> 40;
		uint64_t divisor_part = 1 + ( random.next ( ) >> random.between ( 40, 63 ) );
		int32_t low = random.between ( -149, 40 );
		int32_t shift = i % 3 == 0 ? 0 : random.between ( 0, 60 );
		uint64_t rest = math_shift_rest ( value_part, shift, divisor_part, parity );
		bool up = rest * 2 > divisor_part || ( rest * 2 == divisor_part && parity != 0 );
		float value = stock::scale_exponent ( static_cast < float > ( value_part ), low + shift );
		float divisor = stock::scale_exponent ( static_cast < float > ( divisor_part ), low );
		float wanted = stock::scale_exponent ( static_cast < float > ( up ? divisor_part - rest : rest ), low );

		if ( up )
			wanted = -wanted;

		if ( i % 2 == 1 ) {

			value = -value;
			wanted = -wanted;

		}

		if ( !math_same_float ( report, stock::remainder ( value, divisor ), wanted, "float remainder differs from shift and subtract" ) )
			wrong++;

	}

}

void tests::scalar_wrap_stays_inside_the_range ( check& report ) {

	math_random random;
	bool inside = true;

	math_same_double ( report, stock::wrap ( 370.0, 0.0, 360.0 ), 10.0, "wrap past the top" );
	math_same_double ( report, stock::wrap ( -10.0, 0.0, 360.0 ), 350.0, "wrap below the bottom" );
	math_same_double ( report, stock::wrap ( 360.0, 0.0, 360.0 ), 0.0, "the top wraps to the bottom" );
	math_same_double ( report, stock::wrap ( 0.0, 0.0, 360.0 ), 0.0, "the bottom stays" );
	math_same_double ( report, stock::wrap ( 5.0, -2.0, 2.0 ), 1.0, "wrap into a range around zero" );
	math_same_float ( report, stock::wrap ( 7.5f, 1.0f, 3.0f ), 1.5f, "float wrap" );
	math_same_float ( report, stock::wrap ( 9.0f, 4.0f, 4.0f ), 4.0f, "an empty range gives its start" );
	math_same_float ( report, stock::wrap ( 9.0f, 4.0f, 2.0f ), 4.0f, "a backward range gives its start" );
	math_same_float ( report, stock::wrap ( -1e-30f, 0.0f, 1.0f ), 0.0f, "a tiny negative value does not land on the top" );
	report.expect ( stock::is_nan ( stock::wrap ( stock::double_nan, 0.0, 1.0 ) ) && stock::is_nan ( stock::wrap ( stock::float_infinity, 0.0f, 1.0f ) ), "wrap of NaN or infinity is NaN" );

	for ( int32_t i = 0; i < 20000; i++ ) {

		float value = random.any_float ( -30, 30 );
		float placed = stock::wrap ( value, -stock::pi_float, stock::pi_float );
		double wide = stock::wrap ( random.any_double ( -60, 60 ), 0.0, stock::tau );

		inside = inside && placed >= -stock::pi_float && placed < stock::pi_float && wide >= 0.0 && wide < stock::tau;

	}

	report.expect ( inside, "every wrapped value is at or above the start and below the end" );

}

void tests::scalar_next_after_steps_one_value ( check& report ) {

	float float_zero = 0.0f;
	double double_zero = 0.0;

	math_same_double ( report, stock::next_after ( 1.0, 2.0 ), 1.0 + stock::double_epsilon, "one step above one" );
	math_same_double ( report, stock::next_after ( 1.0, 0.0 ), 1.0 - stock::double_epsilon * 0.5, "one step below one" );
	math_same_double ( report, stock::next_after ( 0.0, 1.0 ), stock::double_from_bits ( 1 ), "one step above zero" );
	math_same_double ( report, stock::next_after ( 0.0, -1.0 ), stock::double_from_bits ( SCALAR_DOUBLE_SIGN | 1 ), "one step below zero" );
	math_same_double ( report, stock::next_after ( -double_zero, 1.0 ), stock::double_from_bits ( 1 ), "one step above a negative zero" );
	math_same_double ( report, stock::next_after ( stock::double_from_bits ( SCALAR_DOUBLE_SIGN | 1 ), 1.0 ), -double_zero, "the smallest negative steps to -0" );
	math_same_double ( report, stock::next_after ( stock::double_most, stock::double_infinity ), stock::double_infinity, "the largest double steps to infinity" );
	math_same_double ( report, stock::next_after ( stock::double_infinity, 0.0 ), stock::double_most, "infinity steps down to the largest double" );
	math_same_double ( report, stock::next_after ( -2.0, -3.0 ), stock::double_from_bits ( 0xC000000000000001ull ), "a negative value steps away from zero" );
	math_same_double ( report, stock::next_after ( 3.0, 3.0 ), 3.0, "equal values give the target" );
	math_same_double ( report, stock::next_after ( double_zero, -double_zero ), -double_zero, "+0 toward -0 gives -0" );
	report.expect ( stock::is_nan ( stock::next_after ( stock::double_nan, 1.0 ) ) && stock::is_nan ( stock::next_after ( 1.0, stock::double_nan ) ), "next_after with NaN is NaN" );
	math_same_float ( report, stock::next_after ( 1.0f, 2.0f ), 1.0f + stock::float_epsilon, "one float step above one" );
	math_same_float ( report, stock::next_after ( 1.0f, 0.0f ), 1.0f - stock::float_epsilon * 0.5f, "one float step below one" );
	math_same_float ( report, stock::next_after ( float_zero, -1.0f ), stock::float_from_bits ( SCALAR_FLOAT_SIGN | 1 ), "one float step below zero" );
	math_same_float ( report, stock::next_after ( stock::float_most, stock::float_infinity ), stock::float_infinity, "the largest float steps to infinity" );
	math_same_float ( report, stock::next_after ( stock::float_least, 0.0f ), stock::float_from_bits ( 0x007FFFFFu ), "the smallest normal float steps into the subnormals" );
	report.expect ( stock::is_nan ( stock::next_after ( stock::float_nan, 1.0f ) ) && stock::is_nan ( stock::next_after ( 1.0f, stock::float_nan ) ), "float next_after with NaN is NaN" );

}

void tests::scalar_split_and_scale_exponent_round_once ( check& report ) {

	math_random random;
	int32_t exponent = 99;
	int32_t wrong = 0;

	math_same_double ( report, stock::split_exponent ( 8.0, exponent ), 0.5, "eight is a half times two to the fourth" );
	report.same ( exponent, 4, "the exponent of eight" );
	math_same_double ( report, stock::split_exponent ( -0.75, exponent ), -0.75, "a value already in range keeps its fraction" );
	report.same ( exponent, 0, "the exponent of a value already in range" );
	math_same_double ( report, stock::split_exponent ( stock::double_from_bits ( 1 ), exponent ), 0.5, "the smallest double splits to a half" );
	report.same ( exponent, -1073, "the exponent of the smallest double" );
	math_same_double ( report, stock::split_exponent ( stock::double_most, exponent ), 1.0 - stock::double_epsilon * 0.5, "the largest double splits to just below one" );
	report.same ( exponent, 1024, "the exponent of the largest double" );
	exponent = 99;
	math_same_double ( report, stock::split_exponent ( -0.0, exponent ), -0.0, "zero splits to itself" );
	report.same ( exponent, 0, "the exponent of zero" );
	math_same_double ( report, stock::split_exponent ( stock::double_infinity, exponent ), stock::double_infinity, "infinity splits to itself" );
	report.expect ( stock::is_nan ( stock::split_exponent ( stock::double_nan, exponent ) ), "NaN splits to NaN" );
	math_same_float ( report, stock::split_exponent ( 8.0f, exponent ), 0.5f, "float eight is a half times two to the fourth" );
	report.same ( exponent, 4, "the exponent of float eight" );
	math_same_float ( report, stock::split_exponent ( stock::float_from_bits ( 1 ), exponent ), 0.5f, "the smallest float splits to a half" );
	report.same ( exponent, -148, "the exponent of the smallest float" );
	math_same_float ( report, stock::split_exponent ( stock::float_from_bits ( 0x00000003u ), exponent ), 0.75f, "a subnormal float is brought into range" );
	report.same ( exponent, -147, "the exponent of a subnormal float" );
	math_same_double ( report, stock::scale_exponent ( 1.0, 2000 ), stock::double_infinity, "scaling past the top gives infinity" );
	math_same_double ( report, stock::scale_exponent ( -1.0, 2000 ), -stock::double_infinity, "scaling a negative past the top gives negative infinity" );
	math_same_double ( report, stock::scale_exponent ( 1.0, -2000 ), 0.0, "scaling past the bottom gives zero" );
	math_same_double ( report, stock::scale_exponent ( -1.0, LATHE_INT32_LEAST ), -0.0, "scaling a negative past the bottom gives -0" );
	math_same_double ( report, stock::scale_exponent ( 1.0, LATHE_INT32_MOST ), stock::double_infinity, "the largest exponent gives infinity" );
	math_same_double ( report, stock::scale_exponent ( stock::double_most, -2098 ), stock::double_from_bits ( 1 ), "the largest double scaled to the bottom rounds up to the smallest" );
	math_same_double ( report, stock::scale_exponent ( stock::double_from_bits ( 1 ), 2097 ), stock::scale_exponent ( 1.0, 1023 ), "the smallest double scaled to the top" );
	math_same_double ( report, stock::scale_exponent ( stock::double_from_bits ( 3 ), -1 ), stock::double_from_bits ( 2 ), "a tie at 1.5 steps rounds to the even 2" );
	math_same_double ( report, stock::scale_exponent ( stock::double_from_bits ( 1 ), -1 ), 0.0, "a tie at 0.5 steps rounds to the even 0" );
	math_same_double ( report, stock::scale_exponent ( stock::double_from_bits ( 5 ), -1 ), stock::double_from_bits ( 2 ), "a tie at 2.5 steps rounds to the even 2" );
	math_same_double ( report, stock::scale_exponent ( stock::double_from_bits ( 7 ), -2 ), stock::double_from_bits ( 2 ), "1.75 steps rounds to 2" );
	math_same_double ( report, stock::scale_exponent ( stock::double_from_bits ( 0x000FFFFFFFFFFFFFull ), 1 ), stock::double_from_bits ( 0x001FFFFFFFFFFFFEull ), "a subnormal doubles into the normal range" );
	math_same_double ( report, stock::scale_exponent ( stock::double_infinity, -5 ), stock::double_infinity, "infinity stays" );
	report.expect ( stock::is_nan ( stock::scale_exponent ( stock::double_nan, 3 ) ) && stock::is_nan ( stock::scale_exponent ( stock::float_nan, 3 ) ), "NaN stays" );
	math_same_float ( report, stock::scale_exponent ( 1.0f, 300 ), stock::float_infinity, "float scaling past the top gives infinity" );
	math_same_float ( report, stock::scale_exponent ( 1.0f, -300 ), 0.0f, "float scaling past the bottom gives zero" );
	math_same_float ( report, stock::scale_exponent ( stock::float_from_bits ( 3 ), -1 ), stock::float_from_bits ( 2 ), "a float tie rounds to even" );
	math_same_float ( report, stock::scale_exponent ( stock::float_most, -277 ), stock::float_from_bits ( 1 ), "the largest float scaled to the bottom rounds up to the smallest" );

	for ( int32_t i = 0; i < 20000 && wrong == 0; i++ ) {

		double value = i % 7 == 0 ? stock::double_from_bits ( random.next ( ) >> 12 ) : random.any_double ( -1022, 1023 );
		int32_t by = random.between ( -1074, 1023 );
		double fraction = stock::split_exponent ( value, exponent );

		if ( !math_same_double ( report, stock::scale_exponent ( value, by ), value * math_power_double ( by ), "scaling differs from one multiplication by a power of two" ) )
			wrong++;

		if ( value != 0.0 && ( !( stock::abs ( fraction ) >= 0.5 && stock::abs ( fraction ) < 1.0 ) || !math_same_double ( report, stock::scale_exponent ( fraction, exponent ), value, "split then scale does not give the value back" ) ) )
			wrong++;

	}

	for ( int32_t i = 0; i < 20000 && wrong == 0; i++ ) {

		float value = i % 7 == 0 ? stock::float_from_bits ( static_cast < uint32_t > ( random.next ( ) >> 41 ) ) : random.any_float ( -126, 127 );
		int32_t by = random.between ( -149, 127 );
		float fraction = stock::split_exponent ( value, exponent );

		if ( !math_same_float ( report, stock::scale_exponent ( value, by ), value * math_power_float ( by ), "float scaling differs from one multiplication by a power of two" ) )
			wrong++;

		if ( value != 0.0f && ( !( stock::abs ( fraction ) >= 0.5f && stock::abs ( fraction ) < 1.0f ) || !math_same_float ( report, stock::scale_exponent ( fraction, exponent ), value, "float split then scale does not give the value back" ) ) )
			wrong++;

	}

	report.same ( wrong, 0, "values that scaled or split wrongly" );

}

void tests::scalar_integer_conversions_saturate ( check& report ) {

	report.same ( stock::to_int32 ( stock::float_nan ), 0, "NaN converts to zero" );
	report.same ( stock::to_int32 ( 1e20f ), LATHE_INT32_MOST, "a huge float saturates at the top" );
	report.same ( stock::to_int32 ( -1e20f ), LATHE_INT32_LEAST, "a huge negative float saturates at the bottom" );
	report.same ( stock::to_int32 ( stock::float_infinity ), LATHE_INT32_MOST, "infinity saturates at the top" );
	report.same ( stock::to_int32 ( -1.9f ), -1, "conversion drops the fraction toward zero" );
	report.same ( stock::to_int32 ( 2147483520.0f ), 2147483520, "the largest float below the top converts exactly" );
	report.same ( stock::to_int32 ( 2147483647.0 ), LATHE_INT32_MOST, "the top as a double" );
	report.same ( stock::to_int32 ( 2147483646.9 ), 2147483646, "just below the top as a double" );
	report.same ( stock::to_int32 ( -2147483648.9 ), LATHE_INT32_LEAST, "just past the bottom as a double" );
	report.same ( stock::to_int32 ( stock::double_nan ), 0, "a double NaN converts to zero" );
	report.same ( stock::to_int64 ( 9.3e18 ), LATHE_INT64_MOST, "a huge double saturates int64 at the top" );
	report.same ( stock::to_int64 ( -9.3e18 ), LATHE_INT64_LEAST, "a huge negative double saturates int64 at the bottom" );
	report.same ( stock::to_int64 ( 9223372036854774784.0 ), 9223372036854774784ll, "the largest double below the int64 top converts exactly" );
	report.same ( stock::to_int64 ( -9223372036854775808.0 ), LATHE_INT64_LEAST, "the int64 bottom converts exactly" );
	report.same ( stock::to_int64 ( -1e30f ), LATHE_INT64_LEAST, "a huge negative float saturates int64" );
	report.same ( stock::to_int64 ( 123456.75f ), 123456, "a float to int64" );
	report.same ( stock::to_uint32 ( -1.0f ), 0, "a negative saturates unsigned at zero" );
	report.same ( stock::to_uint32 ( 4294967040.0f ), 4294967040ll, "the largest float below the uint32 top converts exactly" );
	report.same ( stock::to_uint32 ( 4294967296.0f ), 4294967295ll, "a float at the uint32 top saturates" );
	report.same ( stock::to_uint32 ( 4294967294.5 ), 4294967294ll, "a double just below the uint32 top" );
	report.same ( stock::to_uint32 ( stock::double_nan ), 0, "NaN converts to unsigned zero" );
	report.expect ( stock::to_uint64 ( 1.8446744073709552e19 ) == LATHE_UINT64_MOST && stock::to_uint64 ( stock::float_infinity ) == LATHE_UINT64_MOST, "the uint64 top saturates" );
	report.expect ( stock::to_uint64 ( 9223372036854775808.0 ) == 9223372036854775808ull && stock::to_uint64 ( 1.2e19 ) == 12000000000000000000ull && stock::to_uint64 ( 18446744073709549568.0 ) == 18446744073709549568ull, "doubles above the int64 top convert exactly" );
	report.expect ( stock::to_uint64 ( -0.5 ) == 0 && stock::to_uint64 ( 0.99f ) == 0 && stock::to_uint64 ( 3.0e19f ) == LATHE_UINT64_MOST, "uint64 edges" );
	report.same ( stock::round_to_int32 ( 2.5f ), 3, "round to int32 takes halves away from zero" );
	report.same ( stock::round_to_int32 ( -2.5 ), -3, "round to int32 of a negative half" );
	report.same ( stock::floor_to_int32 ( -2.5 ), -3, "floor to int32" );
	report.same ( stock::ceil_to_int32 ( -2.5f ), -2, "ceil to int32" );
	report.same ( stock::floor_to_int32 ( 1e30 ), LATHE_INT32_MOST, "floor to int32 saturates" );
	report.same ( stock::round_to_int64 ( 4503599627370495.5 ), 4503599627370496ll, "round to int64" );
	report.same ( stock::floor_to_int64 ( -0.5f ), -1, "floor to int64" );
	report.same ( stock::ceil_to_int64 ( 0.5 ), 1, "ceil to int64" );
	report.same ( stock::ceil_to_int64 ( stock::double_nan ), 0, "ceil to int64 of NaN" );

}

void tests::math_scalar_tests ( suite& into ) {

	into.add ( "scalar_signs_and_classes_read_the_bits", scalar_signs_and_classes_read_the_bits );
	into.add ( "scalar_rounding_matches_whole_number_arithmetic", scalar_rounding_matches_whole_number_arithmetic );
	into.add ( "scalar_rounding_handles_halves_zeros_and_huge_values", scalar_rounding_handles_halves_zeros_and_huge_values );
	into.add ( "scalar_min_max_and_clamp_order_zeros_and_skip_nan", scalar_min_max_and_clamp_order_zeros_and_skip_nan );
	into.add ( "scalar_lerp_remap_and_steps", scalar_lerp_remap_and_steps );
	into.add ( "scalar_fmod_is_exact", scalar_fmod_is_exact );
	into.add ( "scalar_remainder_rounds_the_quotient_to_even", scalar_remainder_rounds_the_quotient_to_even );
	into.add ( "scalar_wrap_stays_inside_the_range", scalar_wrap_stays_inside_the_range );
	into.add ( "scalar_next_after_steps_one_value", scalar_next_after_steps_one_value );
	into.add ( "scalar_split_and_scale_exponent_round_once", scalar_split_and_scale_exponent_round_once );
	into.add ( "scalar_integer_conversions_saturate", scalar_integer_conversions_saturate );

}