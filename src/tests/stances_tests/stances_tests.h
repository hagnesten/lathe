#pragma once

#include "tests/suite/suite.h"
#include "tests/figures_tests/figures_tests.h"
#include "workshop/shell/shell.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/stances/stances.h"

namespace tests {

	extern const char* const stances_test_file;

	bool stances_open ( check& report, const char* letters, animation::stance_set& made );

	void stances_refused ( check& report, const char* letters, const char* wanted );

	void stances_face ( animation::skeleton& out );

	bool stances_bench_open ( check& report, figures_bench& made );

	const animation::stance_set* stances_kept ( );

	void stances_read_write_and_refuse ( check& report );

	void stances_add_to_a_pose_or_hold_it ( check& report );

	void stances_taken_from_a_pose_give_it_back ( check& report );

	void stances_pose_characters_on_the_tick_and_rewind ( check& report );

	void stance_actions_edit_the_file_and_undo ( check& report );

	void stances_are_keyed_by_clips ( check& report );

	void stances_press ( workshop::shell& shell, const char* words );

	void stances_show_in_the_inspector ( check& report );

	void stances_tests ( suite& into );

}