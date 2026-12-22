#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define POLYGON_EARS_MOST 256

namespace models {

	struct polygon_cut {

		stock::list < float > flat;
		stock::list < int32_t > ring;
		stock::list < int32_t > triangles;

	};

	void polygon_facing ( const float* points, int32_t count, float* out );

	float polygon_turning ( const float* a, const float* b, const float* c );

	bool polygon_ear_blocked ( const polygon_cut& cut, int32_t a, int32_t b, int32_t c );

	void polygon_fan ( polygon_cut& cut, int32_t count );

	void polygon_triangulate ( const float* points, int32_t count, polygon_cut& out );

}