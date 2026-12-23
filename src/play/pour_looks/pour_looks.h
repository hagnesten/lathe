#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "graphics/meshes/meshes.h"
#include "physics/geometry/frames/frames.h"
#include "world/world/world.h"

namespace play {

	void pour_looks_gather ( const world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out );

	bool pour_looks_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

	void pour_looks_cage ( const world::world& in, world::entity one, stock::vector3 size, stock::list < stock::vector3d >& out );

	bool pour_looks_box ( const world::world& in, world::entity one, physics::bounds& out );

}