#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"

namespace tests {

	bool ordering_begin ( check& report, materials_case& one );

	graphics::mesh_item ordering_turned ( const char* material, float turn );

	void ordering_mixes_panes_by_how_near_they_are ( check& report );

	void ordering_lets_crossing_panes_cross ( check& report );

	void ordering_follows_the_order_given ( check& report );

	void ordering_comes_from_the_components ( check& report );

	void ordering_matches_on_the_graphics_card ( check& report );

	void ordering_tests ( suite& into );

}