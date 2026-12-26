#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "physics/collision/tree/tree.h"
#include "navigation/building/sources/sources.h"
#include "navigation/finding/paths/paths.h"
#include "navigation/meshes/mesh/mesh.h"

#define LEAPS_WORTH 2.0f
#define LEAPS_APART 0.6f
#define LEAPS_WIDE 0.7f
#define LEAPS_LIFT 0.05f
#define LEAPS_STEPS 8
#define LEAPS_LINES 3
#define LEAPS_FLAT 0.0001f
#define LEAPS_HOP 0.2f

namespace navigation {

	struct leap_place {

		int32_t x = 0;
		int32_t z = 0;

	};

	struct leap_faces {

		stock::list < stock::vector3 > corners;
		bool read = false;

	};

	struct leap_work {

		const mesh_view* view = nullptr;
		const source_set* sources = nullptr;
		const physics::tree* index = nullptr;
		stock::list < leap_faces > faces;
		stock::list < int32_t > solids;
		stock::list < int32_t > near_by;
		path_search search;

	};

	bool leaps_find ( mesh& of, const source_set& sources, const physics::tree& index, const stock::list < leap_place >& dirty, bool all, const stock::list < jump >& before );

	uint64_t leaps_key ( int32_t x, int32_t z );

	float leaps_reach ( const leap_kind& kind, float radius );

	int32_t leaps_margin ( const mesh_settings& settings, const leap_set& kinds );

	void leaps_tile ( leap_work& work, const leap_set& kinds, const mesh_range& range, stock::list < jump >& out );

	void leaps_edge ( leap_work& work, const leap_set& kinds, const mesh_range& range, int32_t polygon, int32_t edge, int32_t first, stock::list < jump >& out );

	bool leaps_try ( leap_work& work, const leap_kind& kind, int32_t polygon, stock::vector3 from, stock::vector3 outward, stock::vector3& landing );

	bool leaps_walks ( leap_work& work, int32_t start, stock::vector3 from, int32_t end, stock::vector3 to, float most );

	uint32_t leaps_way ( uint32_t way, stock::vector3 from, stock::vector3 to );

	stock::vector3 leaps_at ( uint32_t way, stock::vector3 from, stock::vector3 to, float share );

	bool leaps_clear ( leap_work& work, uint32_t way, stock::vector3 from, stock::vector3 to );

	bool leaps_line_clear ( leap_work& work, stock::vector3 from, stock::vector3 to );

	bool leaps_crosses ( stock::vector3 from, stock::vector3 to, stock::vector3 a, stock::vector3 b, stock::vector3 c );

}