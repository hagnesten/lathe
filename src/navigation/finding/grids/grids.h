#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/heap/heap.h"

#define GRIDS_BLOCKED 0
#define GRIDS_STRAIGHT 10
#define GRIDS_DIAGONAL 14
#define GRIDS_NONE -1

namespace navigation {

	struct grid {

		int32_t width = 0;
		int32_t height = 0;
		stock::list < uint8_t > costs;

	};

	struct grid_cell {

		int32_t x = 0;
		int32_t y = 0;

	};

	struct grid_open {

		int32_t total = 0;
		int32_t guess = 0;
		int32_t cell = GRIDS_NONE;

	};

	struct grid_search {

		stock::list < int32_t > cost;
		stock::list < int32_t > parent;
		stock::list < uint32_t > stamp;
		stock::list < uint8_t > closed;
		stock::heap < grid_open > open;
		uint32_t now = 0;

	};

	extern const int32_t grids_steps_x [ 8 ];

	extern const int32_t grids_steps_y [ 8 ];

	void grids_start ( grid& into, int32_t width, int32_t height, uint8_t cost );

	void grids_set ( grid& into, int32_t x, int32_t y, uint8_t cost );

	uint8_t grids_get ( const grid& from, int32_t x, int32_t y );

	bool grids_can_step ( const grid& in, int32_t x, int32_t y, int32_t dx, int32_t dy );

	int32_t grids_step_cost ( const grid& in, int32_t x, int32_t y, int32_t dx, int32_t dy );

	int32_t grids_estimate ( int32_t dx, int32_t dy );

	bool grids_find ( const grid& in, grid_search& search, grid_cell from, grid_cell to, stock::list < grid_cell >& out, int32_t& cost );

}