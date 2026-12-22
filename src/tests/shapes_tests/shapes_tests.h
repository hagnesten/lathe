#pragma once

#include "tests/suite/suite.h"
#include "gpu/device/device.h"
#include "graphics/shapes/shapes.h"

#define SHAPES_SCENE_SIZE 64

namespace tests {

	bool shapes_draw_once ( gpu::device on, graphics::shape_drawer& drawer, uint8_t* pixels );

	bool shapes_scene_draw ( gpu::device on, uint8_t* pixels );

	void shape_helpers_place_lines_and_circles ( check& report );

	void shapes_resolve_edges_on_the_reference ( check& report );

	void shapes_match_vulkan ( check& report );

	void shapes_keep_thin_lines_whole ( check& report );

	void shapes_tests ( suite& into );

}