#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "jobs/pool/pool.h"
#include "navigation/finding/routes/routes.h"
#include "navigation/meshes/mesh/mesh.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"

#define WAYASKING_GRAIN 8

namespace play {

	struct wayasking_mesh {

		world::entity one;
		navigation::mesh_view view;

	};

	void wayasking_ways ( world::world& in, const lathe::way_ask* list, int32_t count, lathe::way_found* out, lathe::vector3* corners, int32_t most, jobs::pool* workers );

	int32_t wayasking_mesh_of ( const world::world& in, const stock::list < wayasking_mesh >& meshes, const lathe::way_ask& ask );

	void wayasking_one ( const world::world& in, const navigation::mesh_view& view, navigation::route_search& search, const lathe::way_ask& ask, lathe::way_found& out, lathe::vector3* corners, int32_t most );

}