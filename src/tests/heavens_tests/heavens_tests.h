#pragma once

#include "tests/suite/suite.h"
#include "graphics/meshes/meshes.h"
#include "sdk/lathe/lathe.h"
#include "tests/airs_tests/airs_tests.h"

namespace tests {

	lathe::day_3d heavens_date ( int32_t year, int32_t month, int32_t day, float hour, float latitude );

	float heavens_up ( float rise );

	airs_case heavens_case ( const lathe::day_3d& day );

	void heavens_know_the_sun ( check& report );

	void heavens_know_the_moon ( check& report );

	void heavens_turn_about_the_pole ( check& report );

	void heavens_pass_as_play_goes_on ( check& report );

	void heavens_hand_over_to_the_moon ( check& report );

	void heavens_show_a_moon_and_stars ( check& report );

	void heavens_match_on_the_graphics_card ( check& report );

	void heavens_tests ( suite& into );

}