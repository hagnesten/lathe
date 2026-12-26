#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/heap/heap.h"
#include "stock/math/vectors/vectors.h"
#include "navigation/meshes/mesh/mesh.h"

#define PATHS_NONE -1
#define PATHS_SAME 0.0001f
#define PATHS_ON 0.001f

namespace navigation {

	struct path_node {

		float cost = 0.0f;
		float total = 0.0f;
		int32_t parent = PATHS_NONE;
		uint32_t stamp = 0;
		bool closed = false;
		stock::vector3 at;

	};

	struct path_open {

		float total = 0.0f;
		int32_t polygon = PATHS_NONE;

	};

	struct path_search {

		stock::list < path_node > nodes;
		stock::heap < path_open > open;
		uint32_t stamp = 0;

	};

	struct path_result {

		bool found = false;
		float cost = 0.0f;
		int32_t start = PATHS_NONE;
		int32_t end = PATHS_NONE;
		stock::vector3 from;
		stock::vector3 to;
		stock::list < int32_t > corridor;
		stock::list < stock::vector3 > corners;

	};

	float paths_cost_of ( const mesh_view& in, const float* costs, int32_t polygon );

	float paths_least_cost ( const mesh_view& in, const float* costs );

	bool paths_corridor ( const mesh_view& in, path_search& search, int32_t start, stock::vector3 from, int32_t end, stock::vector3 to, const float* costs, stock::list < int32_t >& out, float& cost, const uint8_t* rooms = nullptr );

	bool paths_portal ( const mesh_view& in, int32_t from, int32_t to, stock::vector3& left, stock::vector3& right );

	bool paths_same ( stock::vector3 a, stock::vector3 b );

	bool paths_on_portal ( stock::vector3 point, stock::vector3 left, stock::vector3 right );

	void paths_pull ( const mesh_view& in, stock::vector3 from, stock::vector3 to, const stock::list < int32_t >& corridor, stock::list < stock::vector3 >& out );

	bool paths_find ( const mesh_view& in, path_search& search, stock::vector3 from, stock::vector3 to, stock::vector3 reach, const float* costs, path_result& out );

	float paths_length ( const stock::list < stock::vector3 >& corners );

}