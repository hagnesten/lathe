#pragma once

#include "tests/suite/suite.h"
#include "stock/numbers/printing/printing.h"

namespace tests {

	struct printing_case {

		const char* given = "";
		const char* wanted = "";

	};

	struct printing_value {

		uint64_t mantissa = 0;
		int32_t twos = 0;

	};

	printing_value printing_exact ( uint64_t bits, int32_t mantissa, int32_t least, int32_t width );

	bool printing_reads_back ( const char* letters, int32_t size, uint64_t bits, bool narrow );

	bool printing_shortest_and_nearest ( uint64_t bits, bool narrow );

	void print_scale_finds_the_decimal_exponent ( check& report );

	void print_writes_known_doubles ( check& report );

	void print_writes_known_floats ( check& report );

	void print_round_trips_random_doubles ( check& report );

	void print_round_trips_random_floats ( check& report );

	void print_round_trips_powers_of_two_and_ten ( check& report );

	void print_picks_the_shortest_and_nearest_digits ( check& report );

	void writer_writes_shortest_reals ( check& report );

	void printing_tests ( suite& into );

}