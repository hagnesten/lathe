#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"

#define SHAKING_SYSTEM "lathe_shake"

namespace play {

	void shaking_add ( world::schedule& plan, const world::type_registry* types );

	void shaking_tick ( world::system_context& context );

	float shaking_jolted ( const world::world& in, world::entity one );

	float shaking_noise ( double at, uint32_t line );

	void shaking_frame ( const world::world& in, world::entity one, stock::vector3d& place, stock::quaternion& turn );

}