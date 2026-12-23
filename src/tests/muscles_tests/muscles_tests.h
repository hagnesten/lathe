#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"

namespace tests {

	bool muscles_stage ( check& report, animator_stage& stage, const char* clip, float muscle, float carry );

	float muscles_gap ( animator_stage& stage, const char* clip, float time, int32_t joint );

	float muscles_hips ( animator_stage& stage );

	float muscles_raised ( const animator_stage& stage, const animation::pose& posed );

	float muscles_bent ( animator_stage& stage );

	void muscles_hit ( animator_stage& stage, stock::vector3 point, stock::vector3 push );

	void muscles_hold_a_pose_against_gravity ( check& report );

	void muscles_stand_as_straight_as_the_clip ( check& report );

	void ragdoll_feet_end_at_the_sole ( check& report );

	void carried_ragdolls_walk_with_their_clip ( check& report );

	void hit_ragdolls_give_way_and_come_back ( check& report );

	void muscles_leave_momentum_as_it_was ( check& report );

	void ragdoll_joints_stay_inside_their_cones ( check& report );

	void muscled_ragdolls_give_the_same_bits ( check& report );

	void muscles_tests ( suite& into );

}