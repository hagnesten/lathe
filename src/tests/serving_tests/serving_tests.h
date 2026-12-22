#pragma once

#include "tests/bodies_tests/bodies_tests.h"
#include "tests/suite/suite.h"
#include "sdk/lathe/lathe.h"

#define SERVING_SCENE_HASH 0x6C8A552C9EEAB7EFull

namespace tests {

	lathe::servo serving_of ( const world::world& game, world::entity one );

	lathe::servo_reach serving_left ( const world::world& game, world::entity one );

	world::entity serving_bar ( world::world& game, int32_t at, world::entity to, lathe::vector3 axis, const lathe::servo& servo );

	world::entity serving_crane ( world::world& game, stock::list < world::entity >& bars );

	void serving_sends ( world::world& game, world::entity hand, const lathe::servo_reach& what );

	stock::vector3d serving_tip ( const world::world& game, world::entity hand );

	void serving_servos_go_where_they_are_told ( check& report );

	void serving_servos_give_way_at_their_strength ( check& report );

	void serving_arms_reach_their_goal ( check& report );

	void serving_arms_keep_to_their_limits ( check& report );

	void serving_hands_turn_with_what_they_reach_for ( check& report );

	void serving_flat_arms_reach ( check& report );

	void serving_action_makes_an_arm_that_reaches ( check& report );

	void serving_scene_ends_in_fixed_bits ( check& report );

	void serving_tests ( suite& into );

}