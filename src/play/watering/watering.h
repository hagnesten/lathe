#pragma once

#include "graphics/canvas/canvas.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"

#define WATERING_SNAP 1.0
#define WATERING_DIM 1.6f
#define WATERING_SKY 0.8f
#define WATERING_SUN 0.35f

namespace play {

	bool watering_covers ( const lathe::water_3d& of, const stock::vector3d& place, double x, double z );

	double watering_rest ( double value, double size );

	void watering_fog ( const lathe::water_3d& of, graphics::mesh_light& light );

	void watering_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, uint64_t game, graphics::scene_view& out );

}