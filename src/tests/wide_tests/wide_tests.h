#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void integers_of_128_bits_match_worked_out_values ( check& report );

	void integers_of_128_bits_travel_through_calls_and_globals ( check& report );

	void integers_of_128_bits_are_checked ( check& report );

	void wide_tests ( suite& into );

}