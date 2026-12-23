#pragma once

#include "tests/suite/suite.h"
#include "play/tiling/tiling.h"
#include "world/world/world.h"
#include "graphics/sprites/sprites.h"

#define TILEWORK_TEST_GRIDS 4
#define TILEWORK_TEST_SHEET 256.0f
#define TILEWORK_TEST_ART 64.0f
#define TILEWORK_TEST_VIEW 90.0f
#define TILEWORK_TEST_ZOOMS 120

namespace tests {

	struct tilework_bench {

		world::world game;
		stock::text root;
		world::entity map;

		~tilework_bench ( );

	};

	bool tilework_bench_start ( check& report, tilework_bench& bench, const char* rules, uint32_t grid, uint32_t width, uint32_t height );

	void tilework_map_set ( tilework_bench& bench, const lathe::tile_map_2d& made );

	bool tilework_row_is ( const tilework_bench& bench, int32_t y, const uint32_t* wanted, int32_t count );

	float tilework_fall ( tilework_bench& bench, float x, float from );

	bool tilework_within ( const stock::vector2* corners, int32_t count, double x, double y );

	void tilework_files_say_what_is_wrong ( check& report );

	void tilework_palette_names_a_broken_file ( check& report );

	void tilework_every_asset_kind_has_a_name ( check& report );

	void tilework_files_come_back_as_written ( check& report );

	void tilework_blends_fit_their_neighbors ( check& report );

	void tilework_blends_fit_hexagons ( check& report );

	void tilework_weights_share_out_the_same_places ( check& report );

	void tilework_runs_show_their_frames ( check& report );

	void tilework_grids_give_each_point_one_cell ( check& report );

	bool tilework_diamond_covers ( const graphics::sprite_instance& one, float x, float y );

	void tilework_diamonds_leave_no_pixel_between_them ( check& report );

	void tilework_diamonds_draw_back_to_front ( check& report );

	void tilework_shapes_hold_and_open_tiles_do_not ( check& report );

	void tilework_physics_follows_the_rules_and_the_grid ( check& report );

	void tilework_events_lay_tiles_that_fit ( check& report );

	void tilework_tests ( suite& into );

}