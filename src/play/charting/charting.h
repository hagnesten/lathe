#pragma once

#include "graphics/canvas/canvas.h"
#include "graphics/meshes/meshes.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"

#define CHARTING_STRENGTH_MOST 8.0f

namespace play {

	world::entity charting_find ( world::world& in, lathe::bake_3d& out );

	void charting_view ( world::world& in, graphics::scene_view& out );

	void charting_drawn ( const world::world& in, world::entity one, graphics::mesh_item& item );

	uint64_t charting_lamp ( const world::world& in, world::entity one, const graphics::mesh_lamp& lamp );

	uint64_t charting_key ( const world::world& in, world::entity one, const graphics::mesh_item& item );

}