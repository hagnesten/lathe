#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"

#define PUSH_LINES_RING 32

namespace play {

	void region_lines_box ( stock::vector3d middle, stock::vector3d half, bool flat, stock::list < stock::vector3d >& out );

	bool overhead_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

	bool push_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

	bool region_lines ( const world::world& in, world::entity one, bool flat, stock::list < stock::vector3d >& out );

}