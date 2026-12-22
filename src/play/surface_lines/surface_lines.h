#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"

#define SURFACE_LINES_RING 0.75f

namespace play {

	bool surface_lines ( const world::world& in, world::entity one, bool flat, stock::list < stock::vector3d >& out );

}