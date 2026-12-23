#pragma once

#include "tests/suite/suite.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "stock/math/positions/positions.h"

#define BODIES_SCENE_HASH 0x31B896F37D2D640Cull

namespace tests {

	struct bodies_bench {

		world::world game;
		world::schedule plan;

	};

	void bodies_bench_start ( bodies_bench& bench );

	world::entity bodies_solid ( world::world& game, double x, double y, double z, uint32_t shape, bool moving );

	world::entity bodies_flat ( world::world& game, double x, double y, uint32_t shape, bool moving );

	void bodies_size ( world::world& game, world::entity one, float x, float y, float z );

	void bodies_run ( bodies_bench& bench, int32_t ticks );

	stock::vector3d bodies_where ( const world::world& game, world::entity one );

	void bodies_scene ( bodies_bench& bench );

	uint64_t bodies_hash ( const world::world& game );

	void bodies_types_name_every_byte ( check& report );

	void bodies_types_match_the_sdk ( check& report );

	void bodies_fall_and_rest_on_colliders ( check& report );

	void bodies_of_two_surface_kinds_slide_and_bounce_apart ( check& report );

	void bodies_collisions_reach_game_code_as_events ( check& report );

	void bodies_follow_their_components ( check& report );

	void bodies_rewind_replays_the_same_bits ( check& report );

	void bodies_scene_ends_in_fixed_bits ( check& report );

	void bodies_planar_bodies_fall_in_their_plane ( check& report );

	void bodies_rays_find_the_nearest_collider ( check& report );

	void bodies_children_move_in_their_parents_frame ( check& report );

	void bodies_outlines_follow_the_collider ( check& report );

	void bodies_editor_fits_a_collider_to_the_solid ( check& report );

	void bodies_editor_gives_flat_shapes_2d_bodies ( check& report );

	void bodies_inspector_names_kinds_and_shapes ( check& report );

	void bodies_any_number_of_workers_gives_the_same_bits ( check& report );

	void bodies_steady_ticks_take_no_memory ( check& report );

	void bodies_thousand_entities_step_within_budget ( check& report );

	void bodies_tests ( suite& into );

}