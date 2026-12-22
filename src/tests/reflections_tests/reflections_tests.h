#pragma once

#include "tests/suite/suite.h"
#include "graphics/canvas/canvas.h"
#include "gpu/device/device.h"

#define REFLECTIONS_TEST_SIZE 96
#define REFLECTIONS_TEST_STEPS 200

namespace tests {

	struct reflections_case {

		stock::text root;
		graphics::mesh_light light;
		float metal = 0.0f;
		float rough = 0.5f;

	};

	float reflections_spread ( float along, float rough );

	stock::vector2 reflections_strength_summed ( float facing, float rough );

	void reflections_strengths_match_a_plain_sum ( check& report );

	void reflections_levels_match_a_plain_sum ( check& report );

	bool reflections_sky_write ( check& report, reflections_case& one, bool split );

	bool reflections_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void reflections_white_ball_vanishes_in_an_even_sky ( check& report );

	bool reflections_draw_four ( gpu::device on, reflections_case& one, stock::list < uint8_t >* pixels, stock::text& why );

	void reflections_match_on_the_graphics_card ( check& report );

	void reflections_tests ( suite& into );

}