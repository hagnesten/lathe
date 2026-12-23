#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/actions/actions.h"
#include "animation/skeletal/skeletons/skeletons.h"

#define FIGURES_TEST_CLOSE 0.0001f

namespace tests {

	struct figures_bench {

		stock::text root;
		journal_bench bench;
		workshop::action_registry registry;
		workshop::action_context at;
		uint64_t hero = 0;

	};

	bool figures_bench_open ( check& report, figures_bench& made );

	void figures_bench_close ( figures_bench& made );

	workshop::action_result figures_act ( figures_bench& made, const char* line );

	float figures_pose_gap ( const animation::pose& a, const animation::pose& b );

	bool figures_pose ( figures_bench& made, animation::pose& out );

	void character_actions_animate_preview_and_undo ( check& report );

	void ragdoll_and_machine_actions_write_their_files ( check& report );

	void selected_characters_draw_their_skeleton ( check& report );

	void characters_are_picked_and_framed_by_their_body ( check& report );

	void swaying_joints_are_added_under_a_character ( check& report );

	void goals_and_feet_are_added_to_a_character ( check& report );

	void figures_tests ( suite& into );

}