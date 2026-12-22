#pragma once

#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"
#include "models/model/model.h"
#include "animation/skeletal/leaning/leaning.h"

namespace tests {

	animation::limb_goal leaning_goal ( uint32_t kind, int32_t joint, stock::vector3 target );

	void leaning_stand ( const animation::skeleton& bones, animation::pose& posed );

	void leaning_reaches ( const animation::skeleton& bones, animation::pose& posed, const stock::list < animation::limb_goal >& goals );

	float leaning_missed ( const animation::skeleton& bones, const animation::pose& posed, int32_t joint, stock::vector3 place );

	void body_reach_leaves_the_trunk_for_near_targets ( check& report );

	void body_reach_crouches_with_both_feet_down ( check& report );

	void body_reach_takes_several_goals_at_once ( check& report );

	void body_reach_moves_smoothly_and_ends_when_out_of_reach ( check& report );

	uint8_t* leaning_holder ( animator_stage& stage, uint32_t kind, const char* joint, const float* place );

	void body_reach_goals_are_solved_together_on_the_tick ( check& report );

	void leaning_tests ( suite& into );

}