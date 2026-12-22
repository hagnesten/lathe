#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"
#include "physics/geometry/frames/frames.h"

#define MOVING_LINES_STEP 0.02
#define MOVING_LINES_MOST 500

namespace play {

	bool moving_lines ( world::world& in, world::entity one, stock::list < stock::vector3d >& out );

	void moving_lines_walker ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

	void moving_lines_thrown ( world::world& in, world::entity one, stock::list < stock::vector3d >& out );

}