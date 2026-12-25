#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "sdk/lathe/lathe.h"

#define KICKING_SYSTEM "lathe_kick"

namespace play {

	void kicking_add ( world::schedule& plan, const world::type_registry* types );

	void kicking_tick ( world::system_context& context );

	bool kicking_advance ( lathe::kick& one, float jolted, float step );

	void kicking_at ( const lathe::kick& one, float age, lathe::vector3& moved, lathe::vector3& turned );

	void kicking_frame ( const world::world& in, world::entity one, stock::vector3d& place, stock::quaternion& turn );

}