#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "graphics/canvas/canvas.h"

#define LENS_TEST_SIZE 64

namespace tests {

	struct lens_case {

		stock::text root;
		graphics::post_settings post;
		float light = 0.0f;
		float bar = 0.0f;
		float half_high = 0.57735f;
		int32_t size = LENS_TEST_SIZE;

	};

	bool lens_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool lens_draw ( check& report, gpu::device on, lens_case& one, stock::list < uint8_t >& pixels );

	float lens_middle ( const stock::list < uint8_t >& pixels, int32_t channel );

	void lens_moves_things_where_its_curve_says ( check& report );

	void lens_fringes_part_colors_toward_the_edge ( check& report );

	void lens_glow_spreads_tints_and_shows_dirt ( check& report );

	void lens_matches_on_the_graphics_card ( check& report );

	void lens_comes_from_the_camera ( check& report );

	void lens_tests ( suite& into );

}