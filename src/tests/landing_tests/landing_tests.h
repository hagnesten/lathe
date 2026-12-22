#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void landings_list_calls_and_what_they_catch ( check& report );

	void frames_follow_the_stack ( check& report );

	void landing_tests ( suite& into );

}