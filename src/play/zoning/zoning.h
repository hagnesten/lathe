#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"
#include "physics/dynamics/zones/zones.h"
#include "play/sharing/sharing.h"
#include "sdk/lathe/lathe.h"

#define ZONING_NEAREST 0.001f

namespace play {

	struct zoning_record {

		uint64_t key = 0;
		uint64_t hash = 0;
		uint64_t within = 0;
		physics::bounds box;

	};

	void zoning_run ( world::world& in, shared_space& of, float step );

	void zoning_winds ( const world::world& in, shared_space& of );

	void zoning_settings ( const world::world& in, world::entity one, bool flat, physics::zone& out );

	bool zoning_read ( const world::world& in, const shared_space& of, world::entity one, physics::zone& out );

	uint64_t zoning_hash ( const world::world& in, const shared_space& of, world::entity one, const physics::zone& from );

	void zoning_wake ( shared_space& of, const stock::list < zoning_record >& before, const stock::list < zoning_record >& now, const stock::list < physics::zone >& zones );

}