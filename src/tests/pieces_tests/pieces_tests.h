#pragma once

#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "tests/solver_tests/solver_tests.h"

namespace tests {

	physics::shape pieces_moved ( physics::shape form, float x, float y, float z );

	int32_t pieces_add ( physics::space& in, const stock::list < physics::shape >& forms, const physics::pose& at, physics::body_kind kind );

	world::entity pieces_under ( world::world& game, world::entity above, double x, double y, double z, float width, float height, float depth );

	void pieces_weigh_as_the_sum_of_their_shapes ( check& report );

	void pieces_stand_and_tip_by_their_common_center ( check& report );

	void pieces_leave_the_space_between_them_open ( check& report );

	void pieces_touch_begin_and_end_once ( check& report );

	void pieces_are_named_by_queries ( check& report );

	void pieces_give_the_same_bits_when_rebuilt ( check& report );

	void pieces_follow_the_scene ( check& report );

	void pieces_roll_in_the_plane ( check& report );

	void pieces_are_made_by_an_action ( check& report );

	void pieces_tests ( suite& into );

}