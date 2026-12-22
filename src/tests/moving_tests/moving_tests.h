#pragma once

#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/animator_tests/animator_tests.h"
#include "sdk/lathe/lathe.h"

#define MOVING_RATES 4
#define MOVING_STEPS 7
#define MOVING_SCENE_HASH 0xE9F4F593DE70F02Aull

namespace tests {

	struct moving_key {

		double time = 0.0;
		uint32_t bit = 0;
		bool down = false;

	};

	void moving_start ( bodies_bench& bench, double step );

	world::entity moving_walker ( world::world& game, double x, double y, double z );

	lathe::walker moving_read ( const world::world& game, world::entity one );

	lathe::vector2 moving_aim ( double time, double turning );

	lathe::input moving_input ( double from, double step, double turning );

	void moving_takes_the_same_keys_to_the_same_place_at_every_tick_rate ( check& report );

	void moving_tells_of_landings_with_their_moment ( check& report );

	void moving_pushes_what_it_walks_into ( check& report );

	void moving_walks_on_a_flat_plane ( check& report );

	void moving_throws_land_in_one_spot ( check& report );

	void moving_swims_in_zones_of_water ( check& report );

	double moving_animated ( check& report, animator_stage& stage, double height, double ahead );

	void moving_follows_the_travel_of_clips ( check& report );

	void moving_arrives_where_a_gesture_brings_it ( check& report );

	uint64_t moving_hash ( const world::world& game );

	void moving_scene ( bodies_bench& bench );

	void moving_gives_the_same_bits_again_and_on_every_worker ( check& report );

	void moving_editor_adds_walkers_and_throws ( check& report );

	void moving_tests ( suite& into );

}