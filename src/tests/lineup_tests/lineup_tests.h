#pragma once

#include "tests/suite/suite.h"
#include "play/lineup/lineup.h"
#include "code/live/screen/screen.h"
#include "gpu/device/device.h"

#define LINEUP_TEST_WIDTH 160
#define LINEUP_TEST_HEIGHT 90

namespace tests {

	struct lineup_bench {

		world::world game;
		world::schedule plan;
		code::module_output output;
		code::live_screen screen;
		play::lineup_shelf shelf;
		stock::text root;
		world::entity eye;
		lathe::camera_2d lens;
		stock::list < world::entity > sprites;

	};

	struct lineup_frames {

		int64_t taken = 0;
		int64_t placed = 0;
		int64_t sorted = 0;
		int64_t named = 0;
		int64_t resolved = 0;
		int64_t sent = 0;

	};

	bool lineup_start ( check& report, lineup_bench& bench );

	world::entity lineup_sprite ( lineup_bench& bench, double x, double y, double z, const char* picture );

	void lineup_put ( world::world& in, world::entity one, int32_t type, const void* value, int32_t bytes );

	void lineup_field ( lineup_bench& bench, int32_t count, int32_t pictures );

	void lineup_draw ( lineup_bench& bench, graphics::canvas& paint, gpu::device on, lineup_frames& out );

	bool lineup_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	int32_t lineup_differs ( lineup_bench& bench, gpu::device on );

	bool lineup_same ( const play::lineup_state& kept, const play::lineup_state& fresh );

	void lineup_still_sprites_cost_nothing ( check& report );

	void lineup_touches_only_what_changed ( check& report );

	void lineup_matches_a_fresh_one ( check& report );

	void lineup_moves_without_looking_again ( check& report );

	void lineup_sheaf_draws_the_same_picture ( check& report );

	void lineup_blends_what_moved ( check& report );

	void lineup_budget ( check& report, int32_t count, double still, double moving );

	void lineup_10000_sprites_within_budget ( check& report );

	void lineup_100000_sprites_within_budget ( check& report );

	void lineup_tests ( suite& into );

}