#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/transforms/transforms.h"
#include "world/world/world.h"
#include "animation/skeletal/hitboxes/hitboxes.h"

namespace play {

	stock::transform hitting_body ( const world::world& in, world::entity one );

	bool hitting_boxes ( const world::world& in, world::entity one, stock::list < animation::hit_capsule >& out );

	bool hitting_ray ( world::world& in, stock::vector3 from, stock::vector3 toward, float reach, world::entity& who, animation::hit_found& out );

}