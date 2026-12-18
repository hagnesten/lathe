#pragma once

#include "stock/essentials/integers/integers.h"

namespace stock {

	struct double_double {

		double high = 0.0;
		double low = 0.0;

	};

	inline double_double quick_two_sum ( double larger, double smaller ) {

		double sum = larger + smaller;

		return { sum, smaller - ( sum - larger ) };

	}

	inline double_double two_sum ( double a, double b ) {

		double sum = a + b;
		double moved = sum - a;

		return { sum, ( a - ( sum - moved ) ) + ( b - moved ) };

	}

	inline double_double split_halves ( double value ) {

		double grown = value * 134217729.0;
		double high = grown - ( grown - value );

		return { high, value - high };

	}

	inline double_double two_product ( double a, double b ) {

		double product = a * b;
		double_double x = split_halves ( a );
		double_double y = split_halves ( b );

		return { product, ( ( x.high * y.high - product ) + x.high * y.low + x.low * y.high ) + x.low * y.low };

	}

	inline double_double operator - ( double_double value ) {

		return { -value.high, -value.low };

	}

	inline double_double operator + ( double_double a, double_double b ) {

		double_double high = two_sum ( a.high, b.high );
		double_double low = two_sum ( a.low, b.low );

		high.low += low.high;
		high = quick_two_sum ( high.high, high.low );
		high.low += low.low;

		return quick_two_sum ( high.high, high.low );

	}

	inline double_double operator + ( double_double a, double b ) {

		double_double sum = two_sum ( a.high, b );

		sum.low += a.low;

		return quick_two_sum ( sum.high, sum.low );

	}

	inline double_double operator - ( double_double a, double_double b ) {

		return a + -b;

	}

	inline double_double operator - ( double_double a, double b ) {

		return a + -b;

	}

	inline double_double operator * ( double_double a, double b ) {

		double_double product = two_product ( a.high, b );

		product.low += a.low * b;

		return quick_two_sum ( product.high, product.low );

	}

	inline double_double operator * ( double_double a, double_double b ) {

		double_double product = two_product ( a.high, b.high );

		product.low += a.high * b.low + a.low * b.high;

		return quick_two_sum ( product.high, product.low );

	}

	inline double_double operator / ( double_double a, double_double b ) {

		double first = a.high / b.high;
		double_double rest = a - b * first;
		double second = rest.high / b.high;

		rest = rest - b * second;

		double third = rest.high / b.high;

		return quick_two_sum ( first, second ) + third;

	}

	inline double_double sqrt ( double_double value ) {

		if ( !( value.high > 0.0 ) )
			return { __builtin_sqrt ( value.high ), 0.0 };

		double root = __builtin_sqrt ( value.high );
		double_double rest = value - two_product ( root, root );

		return quick_two_sum ( root, rest.high / ( root + root ) );

	}

}