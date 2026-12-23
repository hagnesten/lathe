#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void lanes_do_arithmetic_on_four_numbers ( check& report );

	void lanes_compare_and_choose ( check& report );

	void lanes_move_and_spread ( check& report );

	void lanes_shift_by_constants_and_counts ( check& report );

	void lanes_pass_through_calls_and_loops ( check& report );

	void lanes_refuse_bytes_that_are_not_constant ( check& report );

	void lanes_multiply_and_add_with_one_rounding ( check& report );

	void lanes_tests ( suite& into );

}