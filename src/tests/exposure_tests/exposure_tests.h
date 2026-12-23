#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "graphics/canvas/canvas.h"

#define EXPOSURE_TEST_SIZE 64

namespace tests {

	struct exposure_case {

		graphics::exposure_settings eye;
		float light [ 2 ] = { 0.18f, 0.18f };
		double times [ 2 ] = { 0.0, 0.0 };
		int32_t steps = 1;
		float ball = 0.0f;
		float post = 0.0f;

	};

	bool exposure_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool exposure_draw ( check& report, gpu::device on, exposure_case& one, stock::list < uint8_t >& pixels );

	int32_t exposure_corner ( check& report, gpu::device on, exposure_case& one );

	int32_t exposure_shown ( float light );

	void exposure_brings_any_light_to_middle_gray ( check& report );

	void exposure_keeps_nights_dark_and_deserts_bright ( check& report );

	void exposure_leaves_out_the_brightest_part ( check& report );

	void exposure_moves_at_its_own_speed ( check& report );

	void exposure_lifts_and_holds_areas ( check& report );

	void exposure_follows_edges ( check& report );

	void exposure_leaves_no_streaks ( check& report );

	void exposure_matches_on_the_graphics_card ( check& report );

	void exposure_comes_from_the_camera ( check& report );

	void exposure_tests ( suite& into );

}