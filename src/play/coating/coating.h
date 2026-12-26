#pragma once

#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "graphics/meshes/meshes.h"

#define COATING_SLOTS 8

namespace play {

	bool coating_split ( const world::world& in, world::entity one, graphics::mesh_item& item, stock::list < graphics::mesh_item >& out );

}