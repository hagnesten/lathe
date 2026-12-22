#pragma once

#include "tests/suite/suite.h"
#include "tests/flats_tests/flats_tests.h"
#include "sdk/lathe/lathe.h"

namespace tests {

	bool depth_scene ( check& report, flats_scene& scene, stock::vector3d eye, stock::vector3 look, stock::vector3 sun );

	world::entity depth_card ( world::world& game, double z, const char* picture, const char* normals, const char* depths, const lathe::depth_3d& deep, bool flip );

	void depth_type_matches_the_sdk ( check& report );

	void depth_sorts_each_pixel_of_a_card ( check& report );

	void depth_casts_the_shadow_of_its_shape ( check& report );

	void depth_slope_leaves_itself_lit ( check& report );

	void depth_normals_turn_with_the_art ( check& report );

	void depth_smooth_off_keeps_hard_pixels ( check& report );

	void depth_action_gives_art_depth ( check& report );

	void depth_tests ( suite& into );

}