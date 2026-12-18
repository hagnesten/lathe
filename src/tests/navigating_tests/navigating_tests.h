#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "stock/math/positions/positions.h"
#include "sdk/lathe/lathe.h"

#define NAVIGATING_SCENE_MESH_HASH 0x1cb617ce7c5f717cull
#define NAVIGATING_SCENE_HASH 0xcbfcc8204b9b6c82ull

namespace tests {

	struct navigating_bench {

		world::world game;
		world::schedule plan;

	};

	void navigating_bench_start ( navigating_bench& bench );

	world::entity navigating_box ( world::world& game, double x, double y, double z, float width, float height, float depth );

	world::entity navigating_mesh ( world::world& game );

	world::entity navigating_walker ( world::world& game, double x, double z, float to_x, float to_z );

	void navigating_run ( navigating_bench& bench, int32_t ticks );

	stock::vector3d navigating_where ( const world::world& game, world::entity one );

	lathe::nav_agent_3d navigating_agent ( const world::world& game, world::entity one );

	lathe::nav_mesh_3d navigating_baked ( const world::world& game, world::entity one );

	uint64_t navigating_mesh_hash ( const world::world& game, world::entity one );

	uint64_t navigating_hash ( const world::world& game );

	void navigating_scene ( navigating_bench& bench, int32_t walkers );

	void navigating_types_match_the_sdk ( check& report );

	void navigating_mesh_builds_from_static_solids ( check& report );

	void navigating_mesh_rebuilds_only_when_the_scene_changes ( check& report );

	void navigating_agents_reach_their_targets_and_stop ( check& report );

	void navigating_agents_climb_a_ramp_onto_a_platform ( check& report );

	void navigating_agents_keep_apart ( check& report );

	void navigating_areas_and_links_steer_agents ( check& report );

	void navigating_agents_under_a_parent_and_lifted ( check& report );

	void navigating_rewind_replays_the_same_bits ( check& report );

	void navigating_scene_ends_in_fixed_bits ( check& report );

	void navigating_builds_and_steps_within_budget ( check& report );

	void navigating_editor_bakes_and_draws_the_mesh ( check& report );

	void navigating_baked_mesh_survives_a_scene_round_trip ( check& report );

	void navigating_tests ( suite& into );

}