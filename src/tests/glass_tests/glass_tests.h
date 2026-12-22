#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"

namespace tests {

	void glass_scene ( materials_case& one );

	void glass_bends_what_is_behind ( check& report );

	void glass_shows_through_glass ( check& report );

	void glass_matches_on_the_graphics_card ( check& report );

	void glass_tests ( suite& into );

}