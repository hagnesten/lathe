#pragma once

#include "tests/suite/suite.h"
#include "play/lineup/lineup.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"

#define DEPTHS_TEST_ROUNDS 200
#define DEPTHS_TEST_ENTITIES 40

namespace tests {

	struct depths_bench {

		world::world game;
		play::lineup_state kept;
		play::drawing_frame frame;

	};

	void depths_bench_start ( depths_bench& bench );

	world::entity depths_box ( depths_bench& bench, double x, double y, double z );

	void depths_set ( depths_bench& bench, world::entity one, int32_t layer, lathe::vector2 axis, lathe::vector2 foot, bool together );

	bool depths_drawn ( check& report, depths_bench& bench, const world::entity* wanted, int32_t count, const char* what );

	void depths_layers_draw_over_any_depth ( check& report );

	void depths_an_axis_puts_what_stands_lower_in_front ( check& report );

	void depths_a_group_draws_as_one ( check& report );

	void depths_the_kept_list_matches_a_fresh_one ( check& report );

	void depths_actions_move_the_selection_a_layer ( check& report );

	void depths_types_match_the_sdk ( check& report );

	void depths_tests ( suite& into );

}