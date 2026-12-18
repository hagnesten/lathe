#pragma once

#include "tests/suite/suite.h"
#include "stock/numbers/big/big.h"
#include "stock/strings/writer/writer.h"

namespace tests {

	struct numbers_case {

		const char* text = "";
		uint64_t bits = 0;

	};

	struct numbers_whole {

		const char* text = "";
		int32_t used = 0;
		bool fine = false;
		bool range = false;
		int64_t value = 0;

	};

	uint64_t numbers_next ( uint64_t& state );

	int32_t numbers_scaled_order ( const stock::big& a, int32_t a_twos, const stock::big& b, int32_t b_twos );

	bool numbers_nearest ( const stock::big& digits, int32_t power, uint64_t bits, int32_t mantissa, int32_t least );

	void numbers_write_big ( stock::writer& out, const stock::big& value );

	void numbers_halfway ( uint64_t bits, int32_t mantissa, int32_t least, stock::big& digits, int32_t& power );

	void big_numbers_multiply_shift_and_divide ( check& report );

	void tens_table_brackets_every_power ( check& report );

	void scan_reads_whole_numbers ( check& report );

	void scan_reads_hex_numbers ( check& report );

	void scan_reports_how_much_of_a_real_it_used ( check& report );

	void scan_reads_known_hard_doubles ( check& report );

	void scan_reads_known_hard_floats ( check& report );

	void scan_rounds_random_decimals_to_the_nearest ( check& report );

	void scan_breaks_exact_ties_to_even ( check& report );

	void scan_handles_very_long_digit_strings ( check& report );

	void random_follows_the_pcg_reference ( check& report );

	void random_draws_are_fair_and_in_range ( check& report );

	void numbers_tests ( suite& into );

}