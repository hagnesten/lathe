#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "world/world/world.h"

#define PALETTES_TEST_MERGED 5
#define PALETTES_TEST_LOOKS 7

namespace tests {

	bool palettes_lay ( check& report, materials_case& one, world::world& game );

	void palettes_draw_many_materials_at_once ( check& report );

	void palettes_follow_a_changed_material ( check& report );

	void palettes_keep_the_colors_of_points ( check& report );

	void palettes_match_on_the_graphics_card ( check& report );

	void palettes_tests ( suite& into );

}