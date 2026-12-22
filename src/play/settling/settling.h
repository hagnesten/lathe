#pragma once

#include "stock/essentials/integers/integers.h"
#include "jobs/pool/pool.h"
#include "world/world/world.h"
#include "physics/dynamics/bodies/bodies.h"
#include "play/sharing/sharing.h"

#define SETTLING_POSITION 24
#define SETTLING_ROTATION 16

namespace play {

	void settling_write ( world::world& in, shared_space& of, jobs::pool* workers );

	bool settling_fits ( const world::world& in, const world::table& rows, const shared_table& known );

	bool settling_moved ( const shared_space& of, const world::entity* ids, int32_t count );

	shared_part settling_open ( world::world& in, world::table& rows, int32_t chunk, shared_table& known );

	void settling_part ( shared_space& of, const shared_part& part );

	void settling_body ( const physics::body& one, uint8_t* position, uint8_t* rotation, uint8_t* rigid );

	bool settling_reads_back ( const physics::body& one );

}