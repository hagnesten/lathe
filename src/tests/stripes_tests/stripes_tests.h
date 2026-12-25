#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/stripes/stripes.h"
#include "tests/suite/suite.h"

#define STRIPES_TESTS_WIDTH 640
#define STRIPES_TESTS_HEIGHT 360

namespace tests {

	image::stripe_look stripes_drawn ( int32_t across, int32_t down, int32_t period, uint8_t dark, uint8_t light, int32_t wide );

	void stripes_are_found_each_way ( check& report );

	void stripes_that_are_few_faint_or_small_pass ( check& report );

	void stripes_tests ( suite& into );

}