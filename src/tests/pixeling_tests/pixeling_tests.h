#pragma once

#include "tests/suite/suite.h"
#include "tests/flats_tests/flats_tests.h"
#include "sdk/lathe/lathe.h"

#define PIXELING_TEST_BLOCK 4
#define PIXELING_TEST_BLOCKS 24

namespace tests {

	bool pixeling_scene ( check& report, flats_scene& scene );

	world::entity pixeling_solid ( world::world& game, double x, double y, double z, float size, uint32_t shape, const char* palette, stock::vector4 outline );

	bool pixeling_blocks ( check& report, const stock::list < uint8_t >& pixels, uint32_t* out );

	void pixeling_type_matches_the_sdk ( check& report );

	void pixeling_boxes_hold_a_bent_arm ( check& report );

	void pixeling_gather_steps_clips_and_looks ( check& report );

	void pixeling_draws_whole_palette_pixels ( check& report );

	void pixeling_moves_by_whole_pixels ( check& report );

	void pixeling_outline_is_one_pixel_round ( check& report );

	void pixeling_sorts_each_pixel_among_meshes ( check& report );

	void pixeling_pane ( flats_scene& scene, double x, double y, double z, float size, int32_t blend, float strength );

	bool pixeling_inked ( const uint8_t* pixel, const uint8_t* inks );

	void pixeling_palettes_hold_behind_glass_and_glow ( check& report );

	void pixeling_matches_on_the_graphics_card ( check& report );

	void pixeling_lamp_at_the_edge_lights_as_on_a_mesh ( check& report );

	void pixeling_palettes_are_read_again_and_from_a_pack ( check& report );

	void pixeling_tests ( suite& into );

}