#pragma once

#include "graphics/meshes/meshes.h"
#include "world/world/world.h"

#define AIRING_LEAST 0.001f
#define AIRING_MOST 99.0f

namespace play {

	void airing_apply ( world::world& in, world::entity sky, graphics::mesh_light& out );

}