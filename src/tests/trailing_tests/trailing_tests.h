#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "sdk/lathe/lathe.h"

namespace tests {

	void trailing_lay ( materials_case& one, const lathe::trail_3d& of, float up, float deep );

	void trailing_lays_and_lets_go ( check& report );

	void trailing_stops_and_starts_again ( check& report );

	void trailing_is_drawn_along_its_way ( check& report );

	void trailing_is_drawn_in_depth_order ( check& report );

	void trailing_follows_an_entity ( check& report );

	void trailing_matches_on_the_graphics_card ( check& report );

	void trailing_tests ( suite& into );

}