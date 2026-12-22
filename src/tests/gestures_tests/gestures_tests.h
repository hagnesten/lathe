#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "sdk/lathe/lathe.h"
#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"
#include "tests/figures_tests/figures_tests.h"

#define GESTURES_TEST_CLOSE 0.0001f

namespace tests {

	stock::text gestures_machine ( const char* gestures );

	lathe::gesture_3d gestures_run ( const animator_stage& stage );

	void gestures_begin ( animator_stage& stage, const char* gesture, const char* section );

	void gestures_play_once_over_the_states ( check& report );

	void gestures_go_through_their_sections ( check& report );

	void gestures_blend_into_one_another ( check& report );

	void gestures_move_the_character_with_their_clips ( check& report );

	void gestures_are_rewound_with_the_world ( check& report );

	void gesture_files_read_write_and_refuse ( check& report );

	void gesture_actions_edit_the_file_and_undo ( check& report );

	void gesture_view_picks_sections_and_moves_their_ends ( check& report );

	void gestures_tests ( suite& into );

}