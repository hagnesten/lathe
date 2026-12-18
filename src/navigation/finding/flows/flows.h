#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "navigation/finding/grids/grids.h"

#define FLOWS_UNREACHED -1

namespace navigation {

	struct flow_open {

		int32_t distance = 0;
		int32_t cell = GRIDS_NONE;

	};

	struct flow_field {

		int32_t width = 0;
		int32_t height = 0;
		stock::list < int32_t > distance;
		stock::list < int8_t > step_x;
		stock::list < int8_t > step_y;

	};

	void flows_build ( const grid& in, const grid_cell* targets, int32_t count, flow_field& out );

	int32_t flows_distance ( const flow_field& field, grid_cell at );

	grid_cell flows_next ( const flow_field& field, grid_cell at );

	bool flows_walk ( const flow_field& field, grid_cell from, int32_t steps_most, stock::list < grid_cell >& out );

}