#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void eight_lanes_run ( check& report, const char* letters, const int32_t* right, int32_t count, const char* what );

	void eight_lanes_work_in_halves_or_across ( check& report );

	void eight_lanes_load_and_store_where_the_mask_says ( check& report );

	void eight_lanes_answer_yes_or_no ( check& report );

	void eight_lanes_have_four_lane_kin ( check& report );

	void eight_lanes_refuse_bytes_that_are_not_constant ( check& report );

	void eight_lanes_tests ( suite& into );

}