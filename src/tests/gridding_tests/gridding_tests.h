#pragma once

#include "tests/suite/suite.h"
#include "maps/map/map.h"

#define GRIDDING_TEST_KINDS 6

namespace tests {

	void gridding_kind ( int32_t kind, maps::map_document& map );

	void gridding_tiled_foot ( const maps::map_document& map, int32_t column, int32_t row, double& across, double& down );

	void gridding_cells_stand_where_tiled_draws_them ( check& report );

	void gridding_objects_follow_an_isometric_map ( check& report );

	void gridding_map_files_keep_their_grid ( check& report );

	void gridding_tests ( suite& into );

}