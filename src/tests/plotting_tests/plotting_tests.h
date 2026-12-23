#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "sdk/lathe/lathe.h"

namespace tests {

	extern int32_t plotting_known;

	inline constexpr float plotting_points [ 12 ] = { -0.5f, -0.5f, 0.0f, 0.5f, -0.5f, 0.0f, 0.5f, 0.5f, 0.0f, -0.5f, 0.5f, 0.0f };

	inline constexpr uint32_t plotting_corners [ 6 ] = { 0, 1, 2, 0, 2, 3 };

	void plotting_make_glue ( lathe::context& at );

	int32_t plotting_entry ( lathe::registry* into );

	bool plotting_play ( check& report, world::world& game, int32_t ticks );

	graphics::shaped_mesh plotting_square ( );

	void plotting_fills_lists_from_game_code ( check& report );

	void plotting_draws_what_was_filled ( check& report );

	void plotting_shades_without_normals ( check& report );

	void plotting_says_what_is_wrong ( check& report );

	void plotting_frees_what_is_gone ( check& report );

	void plotting_matches_on_the_graphics_card ( check& report );

	void plotting_tests ( suite& into );

}