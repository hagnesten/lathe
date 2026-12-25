#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "stock/containers/list/list.h"

namespace tests {

	bool spilling_begin ( check& report, materials_case& one );

	double spilling_at ( const stock::list < uint8_t >& pixels, int32_t x, int32_t channel );

	void spilling_wall_throws_what_the_ground_sees ( check& report );

	void spilling_lid_hides_the_sky ( check& report );

	void spilling_follows_what_moves ( check& report );

	void spilling_comes_from_the_component ( check& report );

	void spilling_matches_on_the_graphics_card ( check& report );

	void spilling_tests ( suite& into );

}