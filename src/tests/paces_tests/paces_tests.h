#pragma once

#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"
#include "world/world/world.h"

namespace tests {

	world::entity paces_add ( animator_stage& stage, double away );

	world::entity paces_camera ( animator_stage& stage );

	bool paces_open ( check& report, animator_stage& stage );

	void paces_tick ( animator_stage& stage );

	void paces_slow_down_with_distance ( check& report );

	void paces_keep_to_a_budget_of_joints ( check& report );

	void paces_draw_smoothly_between_poses ( check& report );

	void paces_hurry_for_ragdolls_and_rewind ( check& report );

	void paces_do_not_hold_up_a_pose_asked_for ( check& report );

	void paces_tests ( suite& into );

}