#pragma once

#include "tests/suite/suite.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/positions/positions.h"

namespace tests {

	struct plane_bench {

		world::world game;
		world::schedule plan;

	};

	void plane_bench_start ( plane_bench& bench );

	stock::vector3d plane_where ( const world::world& game, world::entity one );

	void plane_run ( plane_bench& bench, int32_t ticks );

	world::entity plane_box ( world::world& game, double x, double y, double z, float wide, float tall, float deep, bool moving );

	void plane_hold ( world::world& game, world::entity one, stock::vector3 across, stock::vector3 up, bool spin );

	world::entity plane_flat ( world::world& game, double x, double y, float leave );

	void plane_types_match_the_sdk ( check& report );

	void plane_holds_a_body_on_a_turned_plane ( check& report );

	void plane_lets_it_spin_only_about_its_normal ( check& report );

	void plane_slope_across_the_plane_cannot_push_it_out ( check& report );

	void plane_handover_keeps_speed_and_spin_out_and_back ( check& report );

	void plane_handover_leaves_a_flattened_view_and_comes_back ( check& report );

	void plane_actions_hold_a_body_and_send_one_out ( check& report );

	void plane_tests ( suite& into );

}