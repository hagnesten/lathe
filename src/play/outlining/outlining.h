#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"
#include "physics/dynamics/space/space.h"
#include "physics/geometry/outlines/outlines.h"

#define OUTLINING_TICK 0.12f
#define OUTLINING_ROUND 6

namespace play {

	bool outlining_used ( const world::world& in, world::entity one );

	uint64_t outlining_hash ( const world::world& in, world::entity one );

	bool outlining_points ( const world::world& in, world::entity one, stock::vector3 scale, stock::list < stock::vector2 >& out, bool& closed );

	void outlining_round ( stock::list < stock::vector2 >& points, bool closed );

	bool outlining_shapes ( const world::world& in, world::entity one, const physics::shape& base, stock::vector3 scale, physics::space& into, stock::list < physics::shape >& out );

	bool outlining_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

}