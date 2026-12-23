#pragma once

#include "graphics/meshes/meshes.h"
#include "graphics/shaped/shaped.h"
#include "sdk/lathe/lathe.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"

namespace play {

	bool plotting_read ( const world::world& in, world::entity one, const lathe::shaped_3d& of, uint64_t game, graphics::shaped_mesh& out );

	void plotting_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, uint64_t game, stock::list < graphics::shaped_mesh >& shaped, stock::list < graphics::mesh_item >& out );

}