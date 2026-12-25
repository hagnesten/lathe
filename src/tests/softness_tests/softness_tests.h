#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "graphics/canvas/canvas.h"

#define SOFTNESS_TEST_SIZE 64
#define SOFTNESS_TEST_AWAY 30.0

namespace tests {

	struct softness_case {

		int32_t kind = MESH_LAMP_PANEL;
		int32_t form = MESH_LAMP_FLAT;
		float wide = 0.8f;
		float edge = 1.0f;
		bool sun = false;
		bool stands = false;
		bool shadows = true;
		bool traced = false;
		graphics::solid_batch kept;

	};

	bool softness_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool softness_draw ( check& report, gpu::device on, const softness_case& one, stock::list < uint8_t >& pixels );

	float softness_shown ( const softness_case& one, float x );

	float softness_part ( bool round, float share );

	void softness_edges_fade_as_the_light_is_covered ( check& report );

	void softness_stays_sharp_without_a_width ( check& report );

	void softness_leaves_open_ground_lit ( check& report );

	void softness_matches_on_the_graphics_card ( check& report );

	void softness_of_rays_follows_the_sun ( check& report );

	void softness_of_rays_ends_without_a_width ( check& report );

	void softness_of_rays_matches_on_the_graphics_card ( check& report );

	void softness_tests ( suite& into );

}