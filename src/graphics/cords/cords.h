#pragma once

#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/names/names.h"

#define CORDS_PIECES 16
#define CORDS_RINGS_MOST 8192
#define CORDS_SIDES_LEAST 3
#define CORDS_SIDES_MOST 64
#define CORDS_NEAR 0.00001f
#define CORDS_SOFT_BEND 0.866f
#define CORDS_HARD_BEND -0.5f

namespace graphics {

	struct mesh_drawer;

	struct cord_mesh {

		stock::name key;
		uint64_t version = 0;
		stock::list < stock::vector3 > points;
		stock::vector3 down = { 0.0f, -1.0f, 0.0f };
		float radius = 0.02f;
		float sag = 0.0f;
		float repeat = 0.0f;
		float metal = 0.0f;
		float rough = 0.5f;
		int32_t sides = 12;
		bool closed = false;
		bool smooth = false;

	};

	struct cord_model {

		stock::list < stock::vector3 > points;
		stock::list < stock::vector3 > normals;
		stock::list < stock::vector2 > across;
		stock::list < uint32_t > corners;

	};

	struct cord_end {

		stock::vector3 at;
		stock::vector3 along;
		stock::vector3 side;
		stock::vector3 other;
		float turn = 0.0f;
		float reach = 0.0f;
		bool joined = false;

	};

	uint64_t cords_version ( const cord_mesh& from );

	bool cords_path ( const cord_mesh& from, stock::list < stock::vector3 >& out );

	void cords_ring ( const cord_mesh& from, const cord_end& end, int32_t sides, cord_model& out );

	void cords_cap ( const cord_mesh& from, const cord_end& end, int32_t sides, bool first, cord_model& out );

	bool cords_model ( const cord_mesh& from, cord_model& out );

	void cords_take ( mesh_drawer& drawer, const cord_mesh& from );

}