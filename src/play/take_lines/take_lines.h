#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"

#define TAKE_LINES_MOST 8000

namespace play {

	bool take_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

}