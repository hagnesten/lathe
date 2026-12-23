#pragma once

#include "tests/suite/suite.h"
#include "tests/lens_tests/lens_tests.h"

#define GLOWS_TEST_BLOOM 16.0f

namespace tests {

	bool glows_begin ( check& report, lens_case& one );

	void glows_measure ( check& report, gpu::device on, lens_case& one, stock::list < uint8_t >& pixels );

	void glows_take_the_shape_of_a_picture ( check& report );

	void glows_match_on_the_graphics_card ( check& report );

	void glows_tests ( suite& into );

}