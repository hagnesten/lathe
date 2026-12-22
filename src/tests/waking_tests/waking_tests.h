#pragma once

#include "stock/essentials/integers/integers.h"
#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"

namespace tests {

	struct waking_bench {

		bodies_bench bodies;
		world::entity floor;
		world::entity wall;
		world::entity lower;
		world::entity upper;
		world::entity far;

	};

	void waking_bench_start ( waking_bench& bench );

	void waking_put ( world::world& game, world::entity one, double x, double y, double z );

	bool waking_asleep ( const world::world& game, world::entity one );

	void waking_a_moved_floor_drops_what_slept_on_it ( check& report );

	void waking_a_body_moved_by_hand_falls_again ( check& report );

	void waking_a_wall_put_into_a_body_pushes_it_out ( check& report );

	void waking_leaves_the_rest_asleep ( check& report );

	void waking_is_the_same_from_a_rebuilt_space ( check& report );

	void waking_tests ( suite& into );

}