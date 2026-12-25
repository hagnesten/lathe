#pragma once

#include "tests/suite/suite.h"
#include "tests/walking_tests/walking_tests.h"
#include "tests/moving_tests/moving_tests.h"

#define CLIMBING_SCENE_HASH 0x13AAED0682CF93A8ull

namespace tests {

	struct climbing_bench {

		physics::space ground;
		physics::walk_settings how;
		physics::walk_ladder ladder;
		walked one;

	};

	void climbing_start ( climbing_bench& bench, stock::vector3d place, bool faces );

	void climbing_go ( climbing_bench& bench, stock::vector3d wish, double seconds, int32_t rate = 64, bool jump = false, bool drop = false );

	void climbing_goes_up_over_the_top_and_down_again ( check& report );

	void climbing_hangs_jumps_and_lets_go ( check& report );

	void climbing_ends_at_sides_and_stops_at_tops ( check& report );

	void climbing_is_the_same_at_every_tick_rate ( check& report );

	void climbing_works_from_zones_in_3d_and_2d ( check& report );

	void climbing_gives_the_same_bits_again_and_on_every_worker ( check& report );

	void climbing_editor_makes_and_draws_ladders ( check& report );

	void climbing_tests ( suite& into );

}