#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/math/vectors/vectors.h"

#define SKINNING_CELL 0.6f
#define SKINNING_REACH 2.0f
#define SKINNING_RADIUS 0.52f
#define SKINNING_ALONE 0.35f
#define SKINNING_CROWD 2.0f
#define SKINNING_SIDE 4
#define SKINNING_NODES 64
#define SKINNING_FAR 1048576

namespace physics {

	struct skin_block {

		stock::vector3 sums [ SKINNING_NODES ];
		float weights [ SKINNING_NODES ] = { };
		int32_t points [ SKINNING_NODES ] = { };

	};

	struct skin_field {

		stock::table < uint64_t, int32_t > places;
		stock::list < skin_block > blocks;
		float cell = 0.0f;
		float reach = 0.0f;
		float radius = 0.0f;
		float alone = 0.0f;

	};

	struct skin {

		stock::list < stock::vector3 > points;
		stock::list < stock::vector3 > normals;
		stock::list < int32_t > corners;

	};

	void skinning_build ( const stock::list < stock::vector3 >& drops, float spacing, skin& out );

	uint64_t skinning_key ( int32_t x, int32_t y, int32_t z );

	int32_t skinning_node ( int32_t x, int32_t y, int32_t z );

	void skinning_drop ( stock::vector3 drop, skin_field& into );

	float skinning_value ( const skin_field& in, int32_t x, int32_t y, int32_t z );

	void skinning_cell ( skin_field& in, const int32_t* at, skin& out );

	void skinning_sides ( const skin_field& in, const int32_t* at, skin& out );

}