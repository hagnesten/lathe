#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "physics/dynamics/space/space.h"
#include "physics/geometry/fields/fields.h"
#include "world/world/world.h"

#define HEIGHTS_LINES 48

namespace play {

	stock::text heights_wrong ( const world::world& in, world::entity one );

	bool heights_still ( const world::world& in, world::entity one );

	uint64_t heights_hash ( const world::world& in, world::entity one );

	bool heights_shape ( const world::world& in, world::entity one, stock::vector3 scale, physics::space& into, physics::shape& out, stock::text& why );

	void heights_lines ( const physics::mesh& ground, stock::list < stock::vector3 >& out );

}