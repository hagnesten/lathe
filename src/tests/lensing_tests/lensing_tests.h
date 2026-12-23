#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"

namespace tests {

	double lensing_covered ( double offset );

	void lensing_keeps_the_plane_in_focus_in_place ( check& report );

	void lensing_shows_what_a_near_thing_hides ( check& report );

	void lensing_spreads_far_lights_into_discs ( check& report );

	void lensing_comes_from_the_component ( check& report );

	void lensing_matches_on_the_graphics_card ( check& report );

	void lensing_tests ( suite& into );

}