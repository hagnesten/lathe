#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "jobs/pool/pool.h"
#include "world/world/world.h"
#include "physics/dynamics/queries/queries.h"
#include "play/sharing/sharing.h"
#include "sdk/lathe/lathe.h"

#define PROBING_GRAIN 64

namespace play {

	struct probing_room {

		world::entity one;
		stock::vector3d place;
		stock::quaternion turn;
		int32_t frame = 0;
		bool apart = false;

	};

	int32_t probing_run ( world::world& in, const lathe::probe& what, lathe::hit* hits, lathe::passage* passages, int32_t most );

	void probing_many ( world::world& in, const lathe::probe* list, int32_t count, lathe::hit* hits, jobs::pool* workers );

	void probing_rooms ( const world::world& in, const shared_space& of, stock::list < probing_room >& out );

	int32_t probing_everywhere ( const world::world& in, const physics::space& space, const stock::list < world::entity >& owners, const stock::list < probing_room >& rooms, const lathe::probe& what, int32_t skip, lathe::hit* hits, lathe::passage* passages, int32_t most );

	lathe::probe probing_asked ( const probing_room& in, const lathe::probe& what );

	lathe::hit probing_told ( const probing_room& in, const lathe::hit& met );

	int32_t probing_in ( const world::world& in, const physics::space& space, const stock::list < world::entity >& owners, const lathe::probe& what, int32_t frame, int32_t skip, lathe::hit* hits, lathe::passage* passages, int32_t most );

	int32_t probing_touching ( const world::world& in, const physics::space& space, const stock::list < world::entity >& owners, const lathe::probe& what, const physics::shape& form, const physics::hull* solid, const physics::query_filter& filter, lathe::hit* hits, int32_t most );

	int32_t probing_through ( const world::world& in, const physics::space& space, const stock::list < world::entity >& owners, const lathe::probe& what, stock::vector3 reach, const physics::query_filter& filter, lathe::passage* passages, int32_t most );

	lathe::probe probing_line ( const float* from, const float* direction, float distance, uint32_t layers, world::entity ignore );

	lathe::hit probing_first ( int32_t found, const lathe::hit* hits, const lathe::passage* passages );

	world::entity probing_ignored ( const lathe::probe& what );

	world::entity probing_owner ( const stock::list < world::entity >& owners, int32_t body, uint64_t source );

	int32_t probing_owned ( const stock::list < world::entity >& owners, world::entity one );

	uint32_t probing_surface ( const world::world& in, world::entity one, bool flat );

}