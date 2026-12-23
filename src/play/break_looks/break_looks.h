#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "graphics/meshes/meshes.h"
#include "play/breaking/breaking.h"
#include "world/world/world.h"

#define BREAK_LOOKS_SHRINK 0.5f

namespace play {

	void break_looks_gather ( const world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out );

	void break_looks_thing ( const world::world& in, const break_thing& what, graphics::mesh_item item, stock::list < graphics::mesh_item >& out );

	void break_looks_edges ( const break_thing& what, const physics::hull& solid, stock::vector3 offset, stock::list < stock::vector3d >& out );

	bool break_looks_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

}