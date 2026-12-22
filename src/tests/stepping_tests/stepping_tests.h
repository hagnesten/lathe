#pragma once

#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"

namespace tests {

	void stepping_ticks ( animator_stage& stage, int32_t count );

	void stepped_characters_hold_their_drawn_pose ( check& report );

	void stepped_clips_draw_whole_steps ( check& report );

	void stepped_materials_hold_while_the_rest_moves ( check& report );

	void stepping_tests ( suite& into );

}