#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "navigation/meshes/mesh/mesh.h"

namespace navigation {

	struct room_door {

		int32_t to = MESH_NONE;
		stock::vector3 sum;
		float wide = 0.0f;
		float nearest = 0.0f;
		int32_t polygon = MESH_NONE;
		stock::vector3 at;

	};

	void rooms_build ( mesh& of );

	void rooms_flood ( mesh& of, int32_t from, int32_t room, stock::list < int32_t >& members );

	void rooms_doors ( mesh& of, const stock::list < int32_t >& members, int32_t room, stock::list < room_door >& doors );

}