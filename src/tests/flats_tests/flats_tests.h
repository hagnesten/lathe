#pragma once

#include "tests/suite/suite.h"
#include "world/world/world.h"
#include "graphics/canvas/canvas.h"
#include "stock/math/positions/positions.h"

#define FLATS_TEST_SIZE 96

namespace tests {

	struct flats_scene {

		world::world game;
		stock::text root;
		graphics::scene_keep kept;
		stock::vector3d eye;

	};

	bool flats_folder ( check& report, stock::text& root );

	void flats_picture ( const stock::text& root, const char* name, int32_t width, int32_t height, const uint8_t* rgba );

	world::entity flats_map ( world::world& game, double x, double y, double z, const char* picture, int32_t tiles, float thickness );

	world::entity flats_solid ( world::world& game, double x, double y, double z, float size, uint32_t shape, const float* color );

	void flats_aim ( world::world& game, world::entity one, stock::vector3 toward );

	bool flats_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool flats_draw_on ( check& report, gpu::device on, flats_scene& scene, stock::list < uint8_t >& pixels );

	bool flats_draw ( check& report, flats_scene& scene, stock::list < uint8_t >& pixels );

	bool flats_build ( check& report, flats_scene& scene, float thickness );

	bool flats_view ( check& report, flats_scene& scene );

	bool flats_shoot_on ( check& report, gpu::device on, flats_scene& scene, stock::list < uint8_t >& pixels );

	bool flats_shoot ( check& report, flats_scene& scene, stock::list < uint8_t >& pixels );

	const uint8_t* flats_at ( const flats_scene& scene, const stock::list < uint8_t >& pixels, double x, double y, double z );

	void flats_type_matches_the_sdk ( check& report );

	void flats_slices_cut_a_cell_and_carve_relief ( check& report );

	void flats_gather_lays_tiles_layers_and_relief ( check& report );

	void flats_turned_tiles_match_the_flat_view ( check& report );

	void flats_draw_in_depth_order_lit_and_shadowed ( check& report );

	void flats_thickness_shows_edge_on ( check& report );

	void flats_action_makes_a_flat ( check& report );

	void flats_tests ( suite& into );

}