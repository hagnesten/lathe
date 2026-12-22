#pragma once

#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "graphics/meshes/meshes.h"
#include "world/tables/tables.h"
#include "world/world/world.h"

#define SINGLING_KINDS 5
#define SINGLING_OWN 2

namespace play {

	void singling_kinds ( const world::world& in, int32_t* kinds );

	bool singling_apart ( const world::world& in, const world::table& rows );

	void singling_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out );

}