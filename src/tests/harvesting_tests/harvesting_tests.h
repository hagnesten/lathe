#pragma once

#include "tests/suite/suite.h"
#include "tests/translating_tests/translating_tests.h"

namespace tests {

	bool harvesting_type ( translating_bench& bench, check& report );

	void harvesting_marks_reach_the_game ( check& report );

	void harvesting_reads_calls_in_code ( check& report );

	void harvesting_adds_what_is_missing ( check& report );

	void harvesting_lists_what_nothing_uses ( check& report );

	void harvesting_tests ( suite& into );

}