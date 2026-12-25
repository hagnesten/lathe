#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"
#include "physics/geometry/frames/frames.h"

#define ZONE_LINES_ARROW 1.5f
#define ZONE_LINES_HEAD 0.3f
#define ZONE_LINES_OPEN 5.0f
#define ZONE_LINES_CELLS 4
#define ZONE_LINES_RUNG 0.3f
#define ZONE_LINES_RUNGS 64
#define ZONE_LINES_FACING 0.05f

namespace play {

	bool zone_lines ( const world::world& in, world::entity one, bool flat, stock::list < stock::vector3d >& out );

	void zone_lines_arrow ( const physics::pose& at, stock::vector3 from, stock::vector3 way, bool flat, stock::vector3d origin, stock::list < stock::vector3d >& out );

	void zone_lines_rungs ( const physics::pose& at, const physics::bounds& box, stock::vector3 way, bool flat, stock::vector3d origin, stock::list < stock::vector3d >& out );

	void zone_lines_level ( const physics::pose& at, const physics::bounds& box, bool flat, stock::vector3d origin, stock::list < stock::vector3d >& out );

}