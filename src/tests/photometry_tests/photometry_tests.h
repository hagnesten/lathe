#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "sdk/lathe/lathe.h"
#include "stock/containers/list/list.h"

#define PHOTOMETRY_TEST_GAPS 3

namespace tests {

	bool photometry_draw ( check& report, gpu::device on, materials_case& one, const lathe::light_3d& light, float away, stock::list < uint8_t >& pixels );

	void photometry_follows_the_definitions ( check& report );

	void photometry_cones_keep_their_lumens ( check& report );

	void photometry_white_follows_its_temperature ( check& report );

	void photometry_lamps_fade_with_the_square_of_the_distance ( check& report );

	void photometry_matches_on_the_graphics_card ( check& report );

	void photometry_comes_from_the_components ( check& report );

	void photometry_tests ( suite& into );

}