#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/matrices/matrices.h"

namespace stock {

	struct quaternion {

		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
		float w = 1.0f;

	};

	constexpr quaternion operator * ( quaternion a, quaternion b ) {

		return {

			a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
			a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
			a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
			a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z

		};

	}

	constexpr vector3 rotate ( quaternion q, vector3 v ) {

		vector3 axis = { q.x, q.y, q.z };
		vector3 twice = cross ( axis, v ) * 2.0f;

		return v + twice * q.w + cross ( axis, twice );

	}

	constexpr float dot ( quaternion a, quaternion b ) {

		return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;

	}

	inline float length ( quaternion a ) {

		return sqrt ( dot ( a, a ) );

	}

	inline quaternion normalize ( quaternion a ) {

		float size = length ( a );

		if ( !( size > 0.0f ) || !is_finite ( size ) )
			return quaternion ( );

		return { a.x / size, a.y / size, a.z / size, a.w / size };

	}

	constexpr quaternion conjugate ( quaternion a ) {

		return { -a.x, -a.y, -a.z, a.w };

	}

	inline quaternion nlerp ( quaternion a, quaternion b, float amount ) {

		if ( dot ( a, b ) < 0.0f )
			b = { -b.x, -b.y, -b.z, -b.w };

		return normalize ( quaternion { lerp ( a.x, b.x, amount ), lerp ( a.y, b.y, amount ), lerp ( a.z, b.z, amount ), lerp ( a.w, b.w, amount ) } );

	}

	quaternion inverse ( quaternion a );

	quaternion axis_angle ( vector3 axis, float angle );

	void to_axis_angle ( quaternion q, vector3& axis, float& angle );

	quaternion from_euler ( float yaw, float pitch, float roll );

	void to_euler ( quaternion q, float& yaw, float& pitch, float& roll );

	quaternion slerp ( quaternion a, quaternion b, float amount );

	quaternion rotation_between ( vector3 from, vector3 to );

	quaternion look_rotation ( vector3 forward, vector3 up );

	matrix3 rotation_matrix ( quaternion q );

	matrix4 rotation ( quaternion q );

	quaternion from_matrix ( const matrix3& m );

	float angle_between ( quaternion a, quaternion b );

	bool near ( quaternion a, quaternion b, float tolerance );

}