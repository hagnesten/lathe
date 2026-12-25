#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/flashes/flashes.h"
#include "tests/suite/suite.h"

#define FLASHES_TESTS_WIDTH 192
#define FLASHES_TESTS_HEIGHT 108

namespace tests {

	void flashes_run ( image::flash_watch& watch, uint32_t first, uint32_t second, double flashes, double seconds, float wide, float high );

	void flashes_more_than_three_a_second_are_found ( check& report );

	void flashes_that_are_small_or_faint_pass ( check& report );

	void flashes_of_red_are_found_apart ( check& report );

	void flashes_tests ( suite& into );

}