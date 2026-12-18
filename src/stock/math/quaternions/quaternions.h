#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/matrices/matrices.h"

namespace stock {

	struct quaternion {

		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
		float w = 1.0f;

	};

	quaternion operator * ( quaternion a, quaternion b );

	float dot ( quaternion a, quaternion b );

	float length ( quaternion a );

	quaternion normalize ( quaternion a );

	quaternion conjugate ( quaternion a );

	quaternion inverse ( quaternion a );

	vector3 rotate ( quaternion q, vector3 v );

	quaternion axis_angle ( vector3 axis, float angle );

	void to_axis_angle ( quaternion q, vector3& axis, float& angle );

	quaternion from_euler ( float yaw, float pitch, float roll );

	void to_euler ( quaternion q, float& yaw, float& pitch, float& roll );

	quaternion slerp ( quaternion a, quaternion b, float amount );

	quaternion nlerp ( quaternion a, quaternion b, float amount );

	quaternion rotation_between ( vector3 from, vector3 to );

	quaternion look_rotation ( vector3 forward, vector3 up );

	matrix3 rotation_matrix ( quaternion q );

	matrix4 rotation ( quaternion q );

	quaternion from_matrix ( const matrix3& m );

	float angle_between ( quaternion a, quaternion b );

	bool near ( quaternion a, quaternion b, float tolerance );

}