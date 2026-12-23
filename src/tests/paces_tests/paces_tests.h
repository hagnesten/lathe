#pragma once

#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"
#include "world/world/world.h"
#include "world/links/smoothing/smoothing.h"

namespace tests {

	world::entity paces_add ( animator_stage& stage, double away );

	world::entity paces_camera ( animator_stage& stage );

	bool paces_open ( check& report, animator_stage& stage );

	void paces_tick ( animator_stage& stage );

	extern const char* const paces_wired_machine;

	void paces_tick_whole ( animator_stage& stage, world::smoothing& smooth );

	float paces_swept ( animator_stage& stage, world::smoothing& smooth, world::entity one );

	void poses_hold_still_in_a_pause ( check& report );

	void paces_slow_down_with_distance ( check& report );

	void paces_take_distances_that_are_no_numbers ( check& report );

	void paces_keep_to_a_budget_of_joints ( check& report );

	void paces_draw_smoothly_between_poses ( check& report );

	void paces_hurry_for_ragdolls_and_rewind ( check& report );

	void paces_do_not_hold_up_a_pose_asked_for ( check& report );

	void paces_tests ( suite& into );

}