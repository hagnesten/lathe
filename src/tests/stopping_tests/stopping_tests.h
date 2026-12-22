#pragma once

#include "stock/essentials/integers/integers.h"
#include "tests/suite/suite.h"
#include "tests/solver_tests/solver_tests.h"

namespace tests {

	void stopping_shoot ( physics::space& in, int32_t body, float x, float y, float z );

	void stopping_fast_shapes_never_pass_a_thin_wall ( check& report );

	void stopping_works_on_a_sheet_of_triangles ( check& report );

	void stopping_a_fast_ball_bounces_where_it_hits ( check& report );

	void stopping_two_fast_balls_meet_in_the_middle ( check& report );

	void stopping_leaves_sliding_and_passing_bodies_alone ( check& report );

	void stopping_tests ( suite& into );

}