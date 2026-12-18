#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "graphics/canvas/canvas.h"

#define LIGHTING_TESTS_SIZE 32

namespace tests {

	struct lighting_seen {

		int32_t layers = 0;
		float ambient [ 4 ] = { };
		float width = 0.0f;
		stock::list < graphics::flat_light > lights;

	};

	void lighting_record ( void* given, const float* ambient, const graphics::flat_light* lights, int32_t count, float width, float height );

	bool lighting_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void lighting_falloff_fades_smoothly ( check& report );

	void lighting_lights_come_from_the_world ( check& report );

	void lighting_layer_multiplies_the_picture ( check& report );

	void lighting_tests ( suite& into );

}