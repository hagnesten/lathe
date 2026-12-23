#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/positions/positions.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"
#include "graphics/meshes/meshes.h"

#define SLOSHING_GRAVITY 9.81f
#define SLOSHING_JUMP 2.0f
#define SLOSHING_DRAG 0.3f
#define SLOSHING_STEEPEST 1.2f
#define SLOSHING_LIGHTEST 2.0f
#define SLOSHING_CALM 0.0001f

namespace play {

	struct slosh_state {

		stock::vector3d place;
		stock::vector3 speed;
		stock::vector3 up;
		stock::vector2 lean;
		stock::vector2 turning;
		stock::vector2 before;

	};

	void sloshing_tick ( world::world& in, float step );

	void sloshing_step ( const lathe::liquid_3d& of, const world::placed_transform& placed, float step, slosh_state& state );

	bool sloshing_read ( const world::world& in, const lathe::liquid_3d& of, slosh_state& out );

	void sloshing_drawn ( const world::world& in, world::entity one, graphics::mesh_item& item );

	void sloshing_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out );

}