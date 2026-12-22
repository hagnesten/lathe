#pragma once

#include "tests/suite/suite.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "stock/math/positions/positions.h"
#include "play/flattening/silhouettes/silhouettes.h"

#define FLATTEN_SCENE_HASH 0x94320B91BCF304F5ull

namespace tests {

	struct flatten_bench {

		world::world game;
		world::schedule plan;

	};

	void flatten_bench_start ( flatten_bench& bench );

	world::entity flatten_block ( world::world& game, double x, double y, double z, float wide, float tall, float deep );

	world::entity flatten_level ( world::world& game, float turn, float ease );

	world::entity flatten_hero ( world::world& game, double x, double y, double z, float size );

	void flatten_run ( flatten_bench& bench, int32_t ticks );

	void flatten_ask ( world::world& game, world::entity level, int32_t steps );

	stock::vector3d flatten_where ( const world::world& game, world::entity one );

	float flatten_area ( const play::flat_shapes& shapes );

	void flatten_scene ( flatten_bench& bench, stock::list < world::entity >& heroes );

	uint64_t flatten_hash ( const world::world& game );

	void flatten_type_matches_the_sdk ( check& report );

	void flatten_projects_a_box_behind_another_as_one ( check& report );

	void flatten_closes_a_gap_with_a_solid_behind ( check& report );

	void flatten_projects_a_ramp ( check& report );

	void flatten_counts_layers_and_marked_meshes ( check& report );

	void flatten_body_lands_on_a_ledge_that_lines_up_from_one_side ( check& report );

	void flatten_rebuilds_the_shapes_on_the_tick_it_turns ( check& report );

	void flatten_turn_keeps_the_screen_place ( check& report );

	void flatten_rays_see_the_flattened_world ( check& report );

	void flatten_camera_draws_straight_on ( check& report );

	void flatten_outlines_show_in_the_scene_view ( check& report );

	void flatten_action_turns_the_view_in_the_editor_and_in_play ( check& report );

	void flatten_ends_in_fixed_bits_after_turns ( check& report );

	void flatten_large_level_steps_within_budget ( check& report );

	void flatten_tests ( suite& into );

}