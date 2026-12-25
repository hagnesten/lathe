#pragma once

#include "graphics/cords/cords.h"
#include "graphics/meshes/meshes.h"
#include "sdk/lathe/lathe.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"

#define CORDING_FINE 16384.0f

namespace play {

	void cording_points ( const world::world& in, world::entity one, const lathe::line_3d& of, stock::list < stock::vector3 >& out );

	bool cording_read ( const world::world& in, world::entity one, const lathe::line_3d& of, uint64_t game, graphics::cord_mesh& out );

	bool cording_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

	void cording_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, uint64_t game, stock::list < graphics::cord_mesh >& cords, stock::list < graphics::mesh_item >& out );

}