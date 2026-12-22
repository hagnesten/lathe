#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/heap/heap.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/math/positions/positions.h"
#include "stock/math/vectors/vectors.h"
#include "play/spatial/walls/walls.h"
#include "sound/effects/bands/bands.h"
#include "world/world/world.h"

#define ROUTES_CELL 0.5f
#define ROUTES_CELLS_MOST 16384
#define ROUTES_CELLS_EACH 512
#define ROUTES_CELLS_FIRST 4096
#define ROUTES_AGAIN 0.1
#define ROUTES_SIDES 6
#define ROUTES_TIGHTEN 4
#define ROUTES_HALVINGS 8
#define ROUTES_BEND_MOST 30.0f

namespace play {

	struct route {

		uint64_t key = 0;
		world::entity source;
		stock::vector3 from;
		stock::vector3 to;
		float most = 0.0f;
		bool seen = false;
		bool known = false;
		bool found = false;
		float length = 0.0f;
		float extra = 0.0f;
		stock::vector3 toward;
		double age = 0.0;

	};

	struct route_cell {

		int32_t x = 0;
		int32_t y = 0;
		int32_t z = 0;
		int32_t before = -1;
		int32_t steps = 0;
		bool done = false;

	};

	struct route_guess {

		int32_t cell = 0;
		int32_t total = 0;
		int32_t left = 0;

	};

	struct routes {

		stock::list < route > all;
		uint64_t searching = 0;
		bool active = false;
		route wanted;
		world::entity around;
		stock::table < uint64_t, route_cell > cells;
		stock::heap < route_guess > open;

	};

	bool routes_before ( const route_guess& a, const route_guess& b );

	const route& routes_ask ( routes& state, const walls& between, uint64_t key, const route& wanted );

	void routes_follow ( routes& state, const walls& between, double seconds );

	void routes_start ( routes& state, const walls& between, const route& wanted );

	void routes_reach ( routes& state, int32_t x, int32_t y, int32_t z, int32_t before, int32_t steps );

	stock::vector3 routes_place ( const routes& state, const route_cell& one );

	void routes_search ( routes& state, const walls& between, int32_t cells );

	void routes_end ( routes& state, const walls& between, int32_t last );

	void routes_pull ( const routes& state, const walls& between, stock::list < stock::vector3 >& points );

	void routes_bend ( float extra, float speed, sound::band_levels& levels );

}