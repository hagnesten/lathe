#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void feeding_reads_steps_and_refuses_mistakes ( check& report );

	void feeding_keeps_a_click_inside_one_batch ( check& report );

	void feeding_holds_keys_and_ticks_with_frames ( check& report );

	void feeding_menus_and_files_carry_icons ( check& report );

	void feeding_turns_the_aim_of_a_game_with_the_mouse ( check& report );

	void feeding_tests ( suite& into );

}