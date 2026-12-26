#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "graphics/splats/stowing/stowing.h"
#include "world/world/world.h"

namespace play {

	void splats_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::splat_item >& out );

}