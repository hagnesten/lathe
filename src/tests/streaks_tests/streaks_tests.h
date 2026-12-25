#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "graphics/streaks/streaks.h"
#include "stock/containers/list/list.h"

#define STREAKS_TEST_SIZE 256

namespace tests {

	bool streaks_begin ( check& report, materials_case& one );

	void streaks_move ( materials_case& one, float x );

	double streaks_light ( const stock::list < uint8_t >& pixels, int32_t x );

	void streaks_expect_ramp ( check& report, const char* what, const stock::list < uint8_t >& pixels, double edge, double wide );

	void streaks_blur_what_moves ( check& report );

	void streaks_blur_with_the_camera ( check& report );

	void streaks_follow_a_turning_box ( check& report );

	void streaks_come_from_the_component ( check& report );

	void streaks_follow_bones ( check& report );

	void streaks_come_from_a_character_that_stands ( check& report );

	void streaks_stretch_particles ( check& report );

	void streaks_match_on_the_graphics_card ( check& report );

	void streaks_tests ( suite& into );

}