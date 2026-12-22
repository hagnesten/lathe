#pragma once

#include "stock/essentials/integers/integers.h"
#include "world/world/world.h"
#include "graphics/meshes/meshes.h"

#define STEPPING_CLOSE 0.000001

namespace play {

	void stepping_tick ( world::world& in );

	int64_t stepping_frame ( double seconds, float rate );

	void stepping_drawn ( const world::world& in, world::entity one, graphics::mesh_item& item );

	void stepping_materials ( const char* words, stock::list < stock::name >& out );

	bool stepping_split ( const world::world& in, world::entity one, graphics::mesh_item& item, graphics::mesh_item& held );

}