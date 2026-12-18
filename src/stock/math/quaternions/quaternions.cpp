#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

stock::quaternion stock::operator * ( quaternion a, quaternion b ) {

	return {

		a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
		a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
		a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
		a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z

	};

}

float stock::dot ( quaternion a, quaternion b ) {

	return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;

}

float stock::length ( quaternion a ) {

	return sqrt ( dot ( a, a ) );

}

stock::quaternion stock::normalize ( quaternion a ) {

	float size = length ( a );

	if ( !( size > 0.0f ) || !is_finite ( size ) )
		return quaternion ( );

	return { a.x / size, a.y / size, a.z / size, a.w / size };

}

stock::quaternion stock::conjugate ( quaternion a ) {

	return { -a.x, -a.y, -a.z, a.w };

}

stock::quaternion stock::inverse ( quaternion a ) {

	float size = dot ( a, a );

	if ( !( size > 0.0f ) || !is_finite ( size ) )
		return quaternion ( );

	return { -a.x / size, -a.y / size, -a.z / size, a.w / size };

}

stock::vector3 stock::rotate ( quaternion q, vector3 v ) {

	vector3 axis = { q.x, q.y, q.z };
	vector3 twice = cross ( axis, v ) * 2.0f;

	return v + twice * q.w + cross ( axis, twice );

}

stock::quaternion stock::axis_angle ( vector3 axis, float angle ) {

	vector3 unit = normalize ( axis );

	if ( length_squared ( unit ) == 0.0f )
		return quaternion ( );

	float s = 0.0f;
	float c = 0.0f;

	sin_cos ( angle * 0.5f, s, c );

	return { unit.x * s, unit.y * s, unit.z * s, c };

}

void stock::to_axis_angle ( quaternion q, vector3& axis, float& angle ) {

	quaternion unit = normalize ( q );

	if ( unit.w < 0.0f )
		unit = { -unit.x, -unit.y, -unit.z, -unit.w };

	vector3 part = { unit.x, unit.y, unit.z };
	float size = length ( part );

	angle = 2.0f * atan2 ( size, unit.w );
	axis = size > 0.0f ? part / size : vector3 { 1.0f, 0.0f, 0.0f };

}

stock::quaternion stock::from_euler ( float yaw, float pitch, float roll ) {

	return axis_angle ( { 0.0f, 1.0f, 0.0f }, yaw ) * axis_angle ( { 1.0f, 0.0f, 0.0f }, pitch ) * axis_angle ( { 0.0f, 0.0f, 1.0f }, roll );

}

void stock::to_euler ( quaternion q, float& yaw, float& pitch, float& roll ) {

	matrix3 m = rotation_matrix ( normalize ( q ) );
	float r00 = m.columns [ 0 ].x;
	float r10 = m.columns [ 0 ].y;
	float r20 = m.columns [ 0 ].z;
	float r11 = m.columns [ 1 ].y;
	float r02 = m.columns [ 2 ].x;
	float r12 = m.columns [ 2 ].y;
	float r22 = m.columns [ 2 ].z;
	float lift = clamp ( -r12, -1.0f, 1.0f );

	pitch = asin ( lift );

	if ( abs ( lift ) > 0.99999f ) {

		roll = 0.0f;
		yaw = atan2 ( -r20, r00 );

		return;

	}

	yaw = atan2 ( r02, r22 );
	roll = atan2 ( r10, r11 );

}

stock::quaternion stock::slerp ( quaternion a, quaternion b, float amount ) {

	float cosine = dot ( a, b );

	if ( cosine < 0.0f ) {

		b = { -b.x, -b.y, -b.z, -b.w };
		cosine = -cosine;

	}

	if ( cosine > 0.9995f )
		return nlerp ( a, b, amount );

	float whole = acos ( clamp ( cosine, -1.0f, 1.0f ) );
	float sine = sin ( whole );
	float first = sin ( ( 1.0f - amount ) * whole ) / sine;
	float second = sin ( amount * whole ) / sine;

	return normalize ( quaternion { a.x * first + b.x * second, a.y * first + b.y * second, a.z * first + b.z * second, a.w * first + b.w * second } );

}

stock::quaternion stock::nlerp ( quaternion a, quaternion b, float amount ) {

	if ( dot ( a, b ) < 0.0f )
		b = { -b.x, -b.y, -b.z, -b.w };

	return normalize ( quaternion { lerp ( a.x, b.x, amount ), lerp ( a.y, b.y, amount ), lerp ( a.z, b.z, amount ), lerp ( a.w, b.w, amount ) } );

}

stock::quaternion stock::rotation_between ( vector3 from, vector3 to ) {

	vector3 a = normalize ( from );
	vector3 b = normalize ( to );

	if ( length_squared ( a ) == 0.0f || length_squared ( b ) == 0.0f )
		return quaternion ( );

	float cosine = dot ( a, b );

	if ( cosine >= 1.0f - 1e-6f )
		return quaternion ( );

	if ( cosine <= -1.0f + 1e-6f ) {

		vector3 axis = any_perpendicular ( a );

		return { axis.x, axis.y, axis.z, 0.0f };

	}

	vector3 axis = cross ( a, b );

	return normalize ( quaternion { axis.x, axis.y, axis.z, 1.0f + cosine } );

}

stock::quaternion stock::look_rotation ( vector3 forward, vector3 up ) {

	vector3 ahead = normalize ( forward );

	if ( length_squared ( ahead ) == 0.0f )
		return quaternion ( );

	vector3 side = normalize ( cross ( ahead, up ) );

	if ( length_squared ( side ) == 0.0f )
		side = any_perpendicular ( ahead );

	matrix3 basis;

	basis.columns [ 0 ] = side;
	basis.columns [ 1 ] = cross ( side, ahead );
	basis.columns [ 2 ] = -ahead;

	return from_matrix ( basis );

}

stock::matrix3 stock::rotation_matrix ( quaternion q ) {

	float xx = q.x * q.x;
	float yy = q.y * q.y;
	float zz = q.z * q.z;
	float xy = q.x * q.y;
	float xz = q.x * q.z;
	float yz = q.y * q.z;
	float wx = q.w * q.x;
	float wy = q.w * q.y;
	float wz = q.w * q.z;
	matrix3 made;

	made.columns [ 0 ] = { 1.0f - 2.0f * ( yy + zz ), 2.0f * ( xy + wz ), 2.0f * ( xz - wy ) };
	made.columns [ 1 ] = { 2.0f * ( xy - wz ), 1.0f - 2.0f * ( xx + zz ), 2.0f * ( yz + wx ) };
	made.columns [ 2 ] = { 2.0f * ( xz + wy ), 2.0f * ( yz - wx ), 1.0f - 2.0f * ( xx + yy ) };

	return made;

}

stock::matrix4 stock::rotation ( quaternion q ) {

	return widen ( rotation_matrix ( q ) );

}

stock::quaternion stock::from_matrix ( const matrix3& m ) {

	float r00 = m.columns [ 0 ].x;
	float r10 = m.columns [ 0 ].y;
	float r20 = m.columns [ 0 ].z;
	float r01 = m.columns [ 1 ].x;
	float r11 = m.columns [ 1 ].y;
	float r21 = m.columns [ 1 ].z;
	float r02 = m.columns [ 2 ].x;
	float r12 = m.columns [ 2 ].y;
	float r22 = m.columns [ 2 ].z;
	float trace = r00 + r11 + r22;
	quaternion made;

	if ( trace > 0.0f ) {

		float s = sqrt ( trace + 1.0f ) * 2.0f;

		made = { ( r21 - r12 ) / s, ( r02 - r20 ) / s, ( r10 - r01 ) / s, 0.25f * s };

	} else if ( r00 > r11 && r00 > r22 ) {

		float s = sqrt ( 1.0f + r00 - r11 - r22 ) * 2.0f;

		made = { 0.25f * s, ( r01 + r10 ) / s, ( r02 + r20 ) / s, ( r21 - r12 ) / s };

	} else if ( r11 > r22 ) {

		float s = sqrt ( 1.0f + r11 - r00 - r22 ) * 2.0f;

		made = { ( r01 + r10 ) / s, 0.25f * s, ( r12 + r21 ) / s, ( r02 - r20 ) / s };

	} else {

		float s = sqrt ( 1.0f + r22 - r00 - r11 ) * 2.0f;

		made = { ( r02 + r20 ) / s, ( r12 + r21 ) / s, 0.25f * s, ( r10 - r01 ) / s };

	}

	return normalize ( made );

}

float stock::angle_between ( quaternion a, quaternion b ) {

	float cosine = abs ( dot ( normalize ( a ), normalize ( b ) ) );

	return 2.0f * acos ( min ( cosine, 1.0f ) );

}

bool stock::near ( quaternion a, quaternion b, float tolerance ) {

	if ( dot ( a, b ) < 0.0f )
		b = { -b.x, -b.y, -b.z, -b.w };

	return abs ( a.x - b.x ) <= tolerance && abs ( a.y - b.y ) <= tolerance && abs ( a.z - b.z ) <= tolerance && abs ( a.w - b.w ) <= tolerance;

}