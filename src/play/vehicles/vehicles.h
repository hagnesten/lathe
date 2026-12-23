#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "physics/vehicles/driving/driving.h"
#include "play/sharing/sharing.h"

#define VEHICLES_TURN 0.10471976f
#define VEHICLES_DEGREE 0.017453293f
#define VEHICLES_LEAST 0.001f

namespace play {

	void vehicles_prepare ( world::world& in );

	void vehicles_run ( world::world& in, shared_space& of, float step );

	void vehicles_wheels ( const world::world& in, world::entity one, stock::list < world::entity >& out );

	void vehicles_read ( const world::world& in, world::entity one, physics::vehicle& out );

	void vehicles_read_wheel ( const world::world& in, world::entity one, stock::vector3 scale, physics::vehicle_wheel& out );

	void vehicles_write ( world::world& in, world::entity one, const physics::vehicle& from );

	void vehicles_write_wheel ( world::world& in, const shared_space& of, world::entity one, stock::vector3 scale, stock::vector3 block, const physics::vehicle_wheel& from );

	void vehicles_put ( world::world& in, world::entity one, int32_t type, const void* bytes, int32_t size );

}