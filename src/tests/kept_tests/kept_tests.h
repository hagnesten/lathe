#pragma once

#include "tests/suite/suite.h"

namespace tests {

	struct kept_tally {

		int32_t letters = 0;
		int32_t first = 0;
		int32_t marks = 0;
		int32_t sum = 0;
		int32_t last = 0;
		int32_t refused = 0;

	};

	void kept_text_and_lists_are_changed_by_a_game ( check& report );

	void kept_tests ( suite& into );

}