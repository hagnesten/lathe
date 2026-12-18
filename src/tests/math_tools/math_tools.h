#pragma once

#include "tests/suite/suite.h"

namespace tests {

	struct math_random {

		uint64_t state = 0x9E3779B97F4A7C15ull;

		uint64_t next ( );

		uint64_t below ( uint64_t limit );

		int32_t between ( int32_t least, int32_t most );

		double unit ( );

		double spread ( double least, double most );

		float any_float ( int32_t least_exponent, int32_t most_exponent );

		double any_double ( int32_t least_exponent, int32_t most_exponent );

	};

	struct math_hash {

		uint64_t value = 14695981039346656037ull;

		void add_bits ( uint64_t bits );

		void add ( float number );

		void add ( double number );

	};

	float math_power_float ( int32_t exponent );

	double math_power_double ( int32_t exponent );

	bool math_same_float ( check& report, float got, float wanted, const char* what );

	bool math_same_double ( check& report, double got, double wanted, const char* what );

	bool math_same_hash ( check& report, uint64_t got, uint64_t wanted, const char* what );

}