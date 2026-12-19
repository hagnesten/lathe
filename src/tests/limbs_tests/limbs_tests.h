#pragma once

#include "tests/suite/suite.h"
#include "models/model/model.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "tests/animator_tests/animator_tests.h"

namespace tests {

	bool limbs_humanoid ( check& report, models::model& made, animation::skeleton& bones );

	stock::vector3 limbs_place ( const animation::skeleton& bones, const animation::pose& posed, int32_t joint );

	stock::vector3 limbs_pointing ( const animation::skeleton& bones, const animation::pose& posed, int32_t joint, stock::vector3 axis );

	world::entity limbs_box ( world::world& game, float x, float y, float z, float wide, float high, float deep );

	void limbs_two_bone_reaches_known_targets ( check& report );

	void limbs_aim_chains_point_through_the_spine ( check& report );

	void limbs_look_at_turns_the_head_within_its_limit ( check& report );

	void ik_goals_reach_on_the_tick ( check& report );

	void feet_stand_on_uneven_ground ( check& report );

	void limbs_tests ( suite& into );

}