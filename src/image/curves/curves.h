#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/scalar/scalar.h"

#define CURVES_LN2_HIGH 6.93147180369123816490e-01
#define CURVES_LN2_LOW 1.90821492927058770002e-10
#define CURVES_LN2_INVERSE 1.44269504088896338700

namespace image {

	constexpr double curve_two_to ( int32_t exponent ) {

		double made = 1.0;
		int32_t left = exponent < -2200 ? -2200 : exponent > 2200 ? 2200 : exponent;

		while ( left > 1023 ) {

			made *= 8.98846567431157953865e307;
			left -= 1023;

		}

		while ( left < -1022 ) {

			made *= 2.22507385850720138309e-308;
			left += 1022;

		}

		return made * stock::double_from_bits ( static_cast < uint64_t > ( left + 1023 ) << 52 );

	}

	constexpr double curve_log ( double value ) {

		if ( !( value > 0.0 ) )
			return -1.0e300;

		int32_t exponent = 0;
		double scaled = value;

		if ( scaled < stock::double_least ) {

			scaled *= 18014398509481984.0;
			exponent = -54;

		}

		uint64_t bits = stock::double_bits ( scaled );

		exponent += static_cast < int32_t > ( ( bits >> 52 ) & 0x7FF ) - 1023;

		double mantissa = stock::double_from_bits ( ( bits & SCALAR_DOUBLE_PART ) | 0x3FF0000000000000ull );

		if ( mantissa > stock::sqrt_two ) {

			mantissa *= 0.5;
			exponent++;

		}

		double ratio = ( mantissa - 1.0 ) / ( mantissa + 1.0 );
		double square = ratio * ratio;
		double sum = 0.0;

		for ( int32_t term = 12; term >= 0; term-- )
			sum = sum * square + 1.0 / static_cast < double > ( 2 * term + 1 );

		return static_cast < double > ( exponent ) * CURVES_LN2_HIGH + ( static_cast < double > ( exponent ) * CURVES_LN2_LOW + 2.0 * ratio * sum );

	}

	constexpr double curve_exp ( double value ) {

		if ( value != value )
			return value;

		if ( value > 709.78 )
			return stock::double_most;

		if ( value < -745.0 )
			return 0.0;

		double turns = stock::floor ( value * CURVES_LN2_INVERSE + 0.5 );
		double rest = ( value - turns * CURVES_LN2_HIGH ) - turns * CURVES_LN2_LOW;
		double sum = 1.0;

		for ( int32_t term = 14; term >= 1; term-- )
			sum = 1.0 + sum * rest / static_cast < double > ( term );

		return sum * curve_two_to ( static_cast < int32_t > ( turns ) );

	}

	constexpr double curve_power ( double value, double exponent ) {

		if ( exponent == 0.0 )
			return 1.0;

		if ( !( value > 0.0 ) )
			return 0.0;

		return curve_exp ( exponent * curve_log ( value ) );

	}

	constexpr double curve_sine_pi ( double value ) {

		double turn = value - 2.0 * stock::floor ( value * 0.5 );
		double sign = 1.0;

		if ( turn >= 1.0 ) {

			turn -= 1.0;
			sign = -1.0;

		}

		if ( turn > 0.5 )
			turn = 1.0 - turn;

		double angle = turn * stock::pi;
		double square = angle * angle;
		double sum = 1.0;

		for ( int32_t term = 12; term >= 1; term-- )
			sum = 1.0 - sum * square / static_cast < double > ( ( 2 * term ) * ( 2 * term + 1 ) );

		return sign * angle * sum;

	}

	constexpr double curve_cosine_pi ( double value ) {

		return curve_sine_pi ( value + 0.5 );

	}

}