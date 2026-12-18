#pragma once

#include "tests/suite/suite.h"

#define CAPTURE_TEST_WIDTH 192
#define CAPTURE_TEST_HEIGHT 108

namespace tests {

	void capture_reads_sizes ( check& report );

	void capture_draws_the_showcase_on_the_reference ( check& report );

	void capture_matches_vulkan ( check& report );

	void capture_tests ( suite& into );

}