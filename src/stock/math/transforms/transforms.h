#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/quaternions/quaternions.h"

namespace stock {

	struct transform {

		vector3 position;
		quaternion rotation;
		vector3 scale = { 1.0f, 1.0f, 1.0f };

	};

	matrix4 transform_matrix ( const transform& t );

	transform transform_combine ( const transform& parent, const transform& child );

	transform transform_inverse ( const transform& t );

	vector3 transform_point ( const transform& t, vector3 point );

	vector3 transform_vector ( const transform& t, vector3 direction );

	vector3 transform_direction ( const transform& t, vector3 direction );

	bool transform_from_matrix ( const matrix4& m, transform& out );

	transform transform_lerp ( const transform& a, const transform& b, float amount );

	bool near ( const transform& a, const transform& b, float tolerance );

}