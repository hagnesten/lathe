#pragma once

#include "stock/essentials/integers/integers.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"
#include "animation/skeletal/wiring/wiring.h"

namespace play {

	void wiring_tick ( world::world& in );

	bool wiring_pose ( const world::world& in, world::entity one, float time, animation::pose& posed );

	const animation::shelf_wiring* wiring_of ( const world::world& in, world::entity one );

	void wiring_controls ( const animation::wiring& of, const lathe::rig_3d& kept, float* out );

	float wiring_time ( const world::world& in );

}