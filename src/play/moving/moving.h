#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "physics/moving/walking/walking.h"
#include "physics/moving/flying/flying.h"
#include "play/sharing/sharing.h"
#include "sdk/lathe/lathe.h"

#define MOVING_SYSTEM "lathe_movement"
#define MOVING_LEVEL 0.999f

namespace play {

	struct moving_place {

		stock::vector3d position;
		stock::quaternion rotation;
		bool flat = false;

	};

	void moving_add ( world::schedule& plan, const world::type_registry* types = nullptr );

	void moving_tick ( world::system_context& context );

	void moving_gather ( const world::world& in, int32_t type, stock::list < world::entity >& out );

	void moving_walk ( world::world& in, world::entity one, double step );

	void moving_waters ( const world::world& in, const shared_space& of, stock::list < physics::walk_water >& out );

	void moving_fly ( world::world& in, world::entity one, double step );

	void moving_flight ( const world::world& in, const shared_space& of, world::entity one, const lathe::thrown& what, const moving_place& at, physics::fly_settings& how, physics::fly_state& state );

	moving_place moving_read ( const world::world& in, world::entity one );

	void moving_write ( world::world& in, world::entity one, const moving_place& at );

	double moving_gravity ( const world::world& in, bool flat );

	world::entity moving_entity ( uint64_t key );

	void moving_settings ( const lathe::walker& from, double gravity, physics::walk_settings& out );

	void moving_push ( world::world& in, const physics::walk_event& met, float mass, bool flat );

}