#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "models/model/model.h"

#define CORES_EVEN 12
#define CORES_PLANES 11
#define CORES_GRID 24
#define CORES_MOST 4
#define CORES_TRIANGLES_MOST 20000
#define CORES_STEPS 16
#define CORES_MARGIN 0.02f
#define CORES_SLACK 0.001f
#define CORES_FLAT 0.00001f
#define CORES_LEAST 0.0625f

namespace models {

	struct model_core {

		stock::vector3 low;
		stock::vector3 high;
		float margin = 0.0f;

	};

	struct core_edge {

		stock::vector3 from;
		stock::vector3 to;
		int32_t way = 1;

	};

	struct core_plane {

		float at = 0.0f;
		float area = 0.0f;

	};

	struct core_state {

		stock::list < stock::vector3 > corners;
		stock::list < core_edge > edges;
		stock::list < core_plane > planes;
		stock::list < int32_t > turns;
		uint32_t rows [ CORES_GRID ] [ CORES_GRID ] = { };
		float lines [ 3 ] [ CORES_GRID + 1 ] = { };
		int32_t cells [ 3 ] = { };
		stock::vector3 low;
		stock::vector3 high;

	};

	bool cores_before ( stock::vector3 a, stock::vector3 b );

	bool cores_edge_before ( const core_edge& a, const core_edge& b );

	bool cores_plane_before ( const core_plane& a, const core_plane& b );

	bool cores_line_before ( const float& a, const float& b );

	bool cores_closed ( core_state& state );

	void cores_planes ( core_state& state, int32_t axis );

	void cores_lines ( core_state& state, int32_t axis );

	bool cores_apart ( const stock::vector3* corners, stock::vector3 axis, stock::vector3 half );

	bool cores_touches ( const stock::vector3* corners, stock::vector3 low, stock::vector3 high );

	bool cores_clean ( const core_state& state, stock::vector3 low, stock::vector3 high );

	stock::vector3 cores_corner ( const core_state& state, int32_t x, int32_t y, int32_t z );

	void cores_span ( const core_state& state, const stock::vector3* at, int32_t axis, int32_t& from, int32_t& to );

	void cores_inside ( core_state& state );

	void cores_clear ( core_state& state );

	bool cores_largest ( const core_state& state, int32_t* low, int32_t* high );

	void cores_grow ( const core_state& state, stock::vector3& low, stock::vector3& high );

	void cores_take ( core_state& state, stock::vector3 low, stock::vector3 high );

	void cores_find ( const model& made, stock::list < model_core >& out );

}