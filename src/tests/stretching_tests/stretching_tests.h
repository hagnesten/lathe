#pragma once

#include "tests/suite/suite.h"
#include "play/stretching/stretching.h"
#include "world/world/world.h"

#define STRETCHING_TEST_ROUNDS 2000

namespace tests {

	struct stretching_bench {

		world::world game;
		world::entity one;
		lathe::sprite_2d sprite;
		lathe::stretch_2d stretch;
		play::drawing_frame frame;

	};

	void stretching_bench_start ( stretching_bench& bench );

	void stretching_pieces ( stretching_bench& bench, stock::list < code::module_picture >& out );

	bool stretching_is ( const code::module_picture& one, float left, float top, float right, float bottom, float u, float v, float wide, float tall );

	void stretching_corners_keep_their_size ( check& report );

	void stretching_repeats_and_cuts_the_last ( check& report );

	void stretching_flips_the_whole_and_leaves_a_frame_hollow ( check& report );

	void stretching_pieces_meet_exactly ( check& report );

	void stretching_draws_and_glows_in_pieces ( check& report );

	void stretching_types_match_the_sdk ( check& report );

	void stretching_tests ( suite& into );

}