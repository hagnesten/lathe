#pragma once

#include "stock/math/vectors/vectors.h"

#define TANGENTS_FLAT 0.000000000001f
#define TANGENTS_LEVEL 0.000001f

namespace models {

	struct tangent_sum {

		stock::vector3 across;
		stock::vector3 down;

	};

	struct tangent_corner {

		const float* position = nullptr;
		const float* uv = nullptr;
		tangent_sum* sum = nullptr;

	};

	void tangents_add ( const tangent_corner* corners );

	void tangents_close ( const float* normal, const tangent_sum& sum, float* out );

}