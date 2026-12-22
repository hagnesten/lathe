#pragma once

#include "stock/essentials/integers/integers.h"
#include "world/world/world.h"
#include "physics/geometry/shapes/shapes.h"
#include "sdk/lathe/lathe.h"

namespace play {

	void surfacing_skin ( const world::world& in, world::entity one, bool flat, physics::surface& out );

	uint64_t surfacing_hash ( const world::world& in, world::entity one, bool flat );

}