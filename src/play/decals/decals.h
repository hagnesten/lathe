#pragma once

#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "graphics/decals/decals.h"
#include "world/world/world.h"

namespace play {

	void decals_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::decal_item >& out );

}