#pragma once

#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "graphics/meshes/meshes.h"
#include "world/world/world.h"

namespace play {

	uint32_t marking_number ( const world::world& in, world::entity one );

	void marking_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out );

}