#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"

#define VEHICLE_LINES_LOAD 0.0001f

namespace play {

	bool vehicle_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

	void vehicle_lines_wheel ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

}