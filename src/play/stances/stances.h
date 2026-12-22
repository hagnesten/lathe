#pragma once

#include "stock/essentials/integers/integers.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"
#include "animation/skeletal/stances/stances.h"

namespace play {

	const animation::shelf_stances* stances_of ( const world::world& in, world::entity one );

	float stances_value ( const lathe::stances_3d& kept, uint32_t key );

	bool stances_pose ( const world::world& in, world::entity one, animation::pose& posed );

}