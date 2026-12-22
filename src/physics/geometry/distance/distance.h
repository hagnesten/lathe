#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/frames/frames.h"

#define DISTANCE_ROUNDS 48
#define DISTANCE_NOTHING 1.0e-14f
#define DISTANCE_ROUNDING 1.0e-12f
#define DISTANCE_PROGRESS 1.0e-5f

namespace physics {

	struct proxy {

		const stock::vector3* points = nullptr;
		int32_t count = 0;
		float radius = 0.0f;

	};

	struct simplex_corner {

		stock::vector3 a;
		stock::vector3 b;
		stock::vector3 w;
		float weight = 0.0f;
		int32_t index_a = 0;
		int32_t index_b = 0;

	};

	struct simplex {

		simplex_corner corners [ 4 ];
		int32_t count = 0;

	};

	struct distance_result {

		stock::vector3 point_a;
		stock::vector3 point_b;
		stock::vector3 normal;
		float distance = 0.0f;
		bool overlap = false;
		int32_t rounds = 0;

	};

	int32_t distance_support ( const proxy& of, stock::vector3 direction );

	distance_result distance_between ( const proxy& a, const proxy& b, const pose& b_to_a );

	bool distance_reduce ( simplex& shape );

	void distance_keep ( simplex& shape, int32_t first, int32_t second, int32_t third, float w0, float w1, float w2 );

	void distance_segment ( simplex& shape );

	void distance_triangle ( simplex& shape );

	bool distance_tetrahedron ( simplex& shape );

	stock::vector3 distance_closest ( const simplex& shape );

}