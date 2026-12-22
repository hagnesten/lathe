#pragma once

#include "tests/suite/suite.h"
#include "graphics/canvas/canvas.h"

#define SHADOW_EDGES_SIZE 128
#define SHADOW_EDGES_LEFT -0.64f
#define SHADOW_EDGES_TOP 5.0f
#define SHADOW_EDGES_PIXEL 0.01f

namespace tests {

	struct shadow_edges_case {

		graphics::mesh_light light;
		bool capped = true;

	};

	bool shadow_edges_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	float shadow_edges_worked ( const float* toward, float x );

	float shadow_edges_seen ( const stock::list < uint8_t >& shaded, const stock::list < uint8_t >& open, int32_t x );

	void shadow_edges_measure ( check& report, gpu::device on );

	void shadow_edges_run_smoothly_round_a_column ( check& report );

	void shadow_edges_run_smoothly_on_the_graphics_card ( check& report );

	void shadow_edges_tests ( suite& into );

}