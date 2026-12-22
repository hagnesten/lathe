#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"
#include "world/cells/cells.h"

#define PACING_SLOWEST_MOST 64

namespace play {

	struct pacing_one {

		world::entity one;
		lathe::pace_3d kept;
		int32_t place = 0;
		int32_t joints = 0;
		int32_t slowest = 1;
		float away = 0.0f;

	};

	void pacing_tick ( world::world& in );

	void pacing_eyes ( world::world& in, stock::list < stock::vector3d >& out );

	int32_t pacing_every ( const lathe::pace_3d& kept, float away );

	bool pacing_busy ( const world::world& in, world::entity one );

	void pacing_share ( world::world& in, int32_t joints, stock::list < pacing_one >& ones );

	bool pacing_poses ( const world::world& in, world::entity one, world::entity only = world::entity ( ) );

	float pacing_step ( const world::world& in, world::entity one, float step );

	float pacing_blend ( const world::world& in, world::entity one, float part );

	void pacing_wake ( world::world& in );

}