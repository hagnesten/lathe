#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"

namespace world {

	struct region_wish {

		uint64_t name = 0;
		double away = 0.0;
		int32_t file = 0;
		int32_t pace = 0;
		bool near = false;

	};

	double regions_away ( const lathe::scene_region& what, stock::vector3d middle, bool flat, stock::vector3d from );

	void regions_visitors ( world& in, stock::list < stock::vector3d >& out );

	void regions_gather ( world& in, stock::list < region_wish >& out );

	void regions_step ( world& in );

}