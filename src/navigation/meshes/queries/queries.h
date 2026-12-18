#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "navigation/meshes/mesh/mesh.h"

#define QUERIES_NONE -1
#define QUERIES_EDGE_SLACK 0.0001f
#define QUERIES_SLIDES 3
#define QUERIES_INSET 0.001f
#define QUERIES_WEIGHT_LEAST 0.0001f

namespace navigation {

	struct closest_hit {

		int32_t polygon = QUERIES_NONE;
		stock::vector3 point;
		float distance = 0.0f;
		bool inside = false;

	};

	struct surface_hit {

		bool hit = false;
		float fraction = 1.0f;
		stock::vector3 point;
		stock::vector3 normal;
		int32_t polygon = QUERIES_NONE;
		stock::list < int32_t > visited;

	};

	float queries_side ( stock::vector3 a, stock::vector3 b, stock::vector3 c );

	stock::vector3 queries_corner ( const mesh_view& in, int32_t polygon, int32_t index );

	bool queries_inside ( const mesh_view& in, int32_t polygon, stock::vector3 point );

	int32_t queries_sample ( const mesh_view& in, const mesh_polygon& one, int32_t x, int32_t z );

	float queries_height ( const mesh_view& in, int32_t polygon, stock::vector3 point );

	float queries_fan_height ( const mesh_view& in, int32_t polygon, stock::vector3 point );

	stock::vector3 queries_on_segment ( stock::vector3 point, stock::vector3 from, stock::vector3 to );

	stock::vector3 queries_closest_on ( const mesh_view& in, int32_t polygon, stock::vector3 point, bool& inside );

	bool queries_passable ( const mesh_view& in, const float* costs, int32_t polygon );

	bool queries_closest ( const mesh_view& in, stock::vector3 point, stock::vector3 reach, const float* costs, closest_hit& out );

	int32_t queries_locate ( const mesh_view& in, stock::vector3 point, float reach_up, float reach_down );

	bool queries_ray ( const mesh_view& in, int32_t start, stock::vector3 from, stock::vector3 to, const float* costs, surface_hit& out );

	int32_t queries_move ( const mesh_view& in, int32_t start, stock::vector3 from, stock::vector3 to, const float* costs, stock::vector3& out );

	int32_t queries_polygons_in_tiles ( const mesh_view& in, stock::vector3 least, stock::vector3 most, stock::list < int32_t >& out );

}