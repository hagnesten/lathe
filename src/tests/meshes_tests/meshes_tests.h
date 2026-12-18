#pragma once

#include "tests/suite/suite.h"
#include "graphics/canvas/canvas.h"

#define MESHES_TEST_SIZE 64

namespace tests {

	void meshes_solids_are_closed_and_unit_sized ( check& report );

	void meshes_draw_lit_solids_with_depth ( check& report );

	bool meshes_test_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void meshes_test_view ( graphics::scene_view& view );

	void meshes_tests ( suite& into );

}