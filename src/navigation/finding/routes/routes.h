#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "navigation/finding/paths/paths.h"
#include "navigation/meshes/mesh/mesh.h"

#define ROUTES_FAR 4.0f
#define ROUTES_STEP 3.0f

namespace navigation {

	struct route_search {

		path_search near;
		path_search far;
		stock::list < int32_t > doors;
		stock::list < int32_t > entered;
		stock::list < uint8_t > rooms;

	};

	bool routes_find ( const mesh_view& in, route_search& search, stock::vector3 from, stock::vector3 to, stock::vector3 reach, const float* costs, path_result& out, bool& more );

	bool routes_rooms ( const mesh_view& in, route_search& search, int32_t start, stock::vector3 from, int32_t end, stock::vector3 to, const float* costs );

	void routes_allow ( const mesh_view& in, int32_t room, stock::list < uint8_t >& out );

}