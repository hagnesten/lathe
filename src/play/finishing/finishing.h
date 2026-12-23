#pragma once

#include "graphics/meshes/meshes.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"

namespace play {

	void finishing_drawn ( const world::world& in, world::entity one, graphics::mesh_item& item );

	void finishing_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out );

}