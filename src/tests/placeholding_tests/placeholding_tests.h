#pragma once

#include "tests/suite/suite.h"

#define PLACEHOLDING_TEST_PIXELS 200

namespace tests {

	void placeholding_shapes_fill_their_square ( check& report );

	void placeholding_action_makes_and_reuses_pictures ( check& report );

	void placeholding_tests ( suite& into );

}