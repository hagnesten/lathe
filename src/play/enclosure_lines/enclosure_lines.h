#pragma once

#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"

namespace play {

	bool enclosure_lines ( const world::world& in, world::entity one, bool flat, stock::list < stock::vector3d >& out );

}