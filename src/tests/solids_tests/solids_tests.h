#pragma once

#include "tests/suite/suite.h"
#include "world/world/world.h"
#include "graphics/canvas/canvas.h"

#define SOLIDS_TEST_SIZE 64
#define SOLIDS_TEST_SMALL 16
#define SOLIDS_TEST_COUNT 1000

namespace tests {

	void solids_field ( world::world& in, stock::list < world::entity >& made );

	void solids_place ( world::world& in, world::entity one, double x, double y, double z );

	bool solids_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool solids_draw ( check& report, const graphics::scene_view& view, stock::list < uint8_t >& pixels, int64_t& triangles );

	void solids_view ( graphics::scene_view& view );

	void solids_gather_only_what_changed ( check& report );

	void solids_follow_parents_and_blending ( check& report );

	void solids_cuts_never_lose_what_shows ( check& report );

	void solids_levels_keep_the_outline_within_a_quarter_pixel ( check& report );

	void solids_whole_view ( const graphics::solid_batch& kept, graphics::scene_view& out );

	void solids_kept_draw_the_same_picture ( check& report );

	void solids_kept_cubes_draw_to_the_pixel ( check& report );

	void solids_draw_only_what_a_view_or_ring_holds ( check& report );

	void solids_shadows_redraw_only_what_changed ( check& report );

	void solids_rings_hold_still_while_the_eye_moves ( check& report );

	bool solids_frame ( graphics::canvas& paint, gpu::device on, gpu::texture target, const graphics::scene_view& view, int64_t& made );

	void solids_still_frames_make_no_memory ( check& report );

	void solids_tests ( suite& into );

}