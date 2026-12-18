#pragma once

#include "tests/suite/suite.h"
#include "world/world/world.h"

namespace tests {

	world::entity tiling_map_make ( world::world& game, uint32_t width, uint32_t height, const char* picture );

	void tiling_types_match_the_sdk ( check& report );

	void tiling_cells_paint_and_read_back ( check& report );

	void tiling_cells_survive_a_scene_round_trip ( check& report );

	void tiling_draws_painted_cells_from_the_sheet ( check& report );

	void tiling_draws_only_cells_in_view ( check& report );

	void tiling_finds_the_cell_under_a_point ( check& report );

	void tiling_tests ( suite& into );

}