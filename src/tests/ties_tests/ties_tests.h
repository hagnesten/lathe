#pragma once

#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"
#include "animation/skeletal/skeletons/skeletons.h"

namespace tests {

	bool ties_arm ( check& report, animation::skeleton& bones );

	world::entity ties_add ( world::world& in, world::entity hero, uint32_t kind, const char* joint, const char* source, world::entity target );

	void ties_follow_at_the_resting_distance ( check& report );

	void ties_take_the_share_they_are_given ( check& report );

	void ties_point_and_stay_upright ( check& report );

	void ties_pass_on_a_share_of_the_twist ( check& report );

	void ties_hold_characters_on_the_tick_and_rewind ( check& report );

	void ties_tests ( suite& into );

}