#include "stock/math/vectors/vectors.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

float stock::dot ( vector2 a, vector2 b ) {

	return a.x * b.x + a.y * b.y;

}

float stock::dot ( vector3 a, vector3 b ) {

	return a.x * b.x + a.y * b.y + a.z * b.z;

}

float stock::dot ( vector4 a, vector4 b ) {

	return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;

}

float stock::cross ( vector2 a, vector2 b ) {

	return a.x * b.y - a.y * b.x;

}

stock::vector3 stock::cross ( vector3 a, vector3 b ) {

	return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };

}

float stock::length ( vector2 a ) {

	return sqrt ( dot ( a, a ) );

}

float stock::length ( vector3 a ) {

	return sqrt ( dot ( a, a ) );

}

float stock::length ( vector4 a ) {

	return sqrt ( dot ( a, a ) );

}

float stock::length_squared ( vector2 a ) {

	return dot ( a, a );

}

float stock::length_squared ( vector3 a ) {

	return dot ( a, a );

}

float stock::distance ( vector2 a, vector2 b ) {

	return length ( a - b );

}

float stock::distance ( vector3 a, vector3 b ) {

	return length ( a - b );

}

stock::vector2 stock::normalize ( vector2 a ) {

	float size = length ( a );

	return size > 0.0f && is_finite ( size ) ? a / size : vector2 ( );

}

stock::vector3 stock::normalize ( vector3 a ) {

	float size = length ( a );

	return size > 0.0f && is_finite ( size ) ? a / size : vector3 ( );

}

stock::vector4 stock::normalize ( vector4 a ) {

	float size = length ( a );

	return size > 0.0f && is_finite ( size ) ? a / size : vector4 ( );

}

stock::vector2 stock::lerp ( vector2 a, vector2 b, float amount ) {

	return { lerp ( a.x, b.x, amount ), lerp ( a.y, b.y, amount ) };

}

stock::vector3 stock::lerp ( vector3 a, vector3 b, float amount ) {

	return { lerp ( a.x, b.x, amount ), lerp ( a.y, b.y, amount ), lerp ( a.z, b.z, amount ) };

}

stock::vector4 stock::lerp ( vector4 a, vector4 b, float amount ) {

	return { lerp ( a.x, b.x, amount ), lerp ( a.y, b.y, amount ), lerp ( a.z, b.z, amount ), lerp ( a.w, b.w, amount ) };

}

stock::vector2 stock::min ( vector2 a, vector2 b ) {

	return { min ( a.x, b.x ), min ( a.y, b.y ) };

}

stock::vector3 stock::min ( vector3 a, vector3 b ) {

	return { min ( a.x, b.x ), min ( a.y, b.y ), min ( a.z, b.z ) };

}

stock::vector2 stock::max ( vector2 a, vector2 b ) {

	return { max ( a.x, b.x ), max ( a.y, b.y ) };

}

stock::vector3 stock::max ( vector3 a, vector3 b ) {

	return { max ( a.x, b.x ), max ( a.y, b.y ), max ( a.z, b.z ) };

}

stock::vector3 stock::abs ( vector3 a ) {

	return { abs ( a.x ), abs ( a.y ), abs ( a.z ) };

}

stock::vector2 stock::perpendicular ( vector2 a ) {

	return { -a.y, a.x };

}

stock::vector2 stock::turn ( vector2 a, float angle ) {

	float s = 0.0f;
	float c = 0.0f;

	sin_cos ( angle, s, c );

	return { a.x * c - a.y * s, a.x * s + a.y * c };

}

stock::vector3 stock::reflect ( vector3 a, vector3 normal ) {

	return a - normal * ( 2.0f * dot ( a, normal ) );

}

stock::vector3 stock::project ( vector3 a, vector3 onto ) {

	float size = dot ( onto, onto );

	return size > 0.0f ? onto * ( dot ( a, onto ) / size ) : vector3 ( );

}

stock::vector3 stock::any_perpendicular ( vector3 a ) {

	vector3 side = abs ( a.x ) <= abs ( a.y ) && abs ( a.x ) <= abs ( a.z ) ? vector3 { 1.0f, 0.0f, 0.0f } : abs ( a.y ) <= abs ( a.z ) ? vector3 { 0.0f, 1.0f, 0.0f } : vector3 { 0.0f, 0.0f, 1.0f };

	return normalize ( cross ( a, side ) );

}

float stock::angle_between ( vector3 a, vector3 b ) {

	return atan2 ( length ( cross ( a, b ) ), dot ( a, b ) );

}

bool stock::near ( vector2 a, vector2 b, float tolerance ) {

	return abs ( a.x - b.x ) <= tolerance && abs ( a.y - b.y ) <= tolerance;

}

bool stock::near ( vector3 a, vector3 b, float tolerance ) {

	return abs ( a.x - b.x ) <= tolerance && abs ( a.y - b.y ) <= tolerance && abs ( a.z - b.z ) <= tolerance;

}

bool stock::near ( vector4 a, vector4 b, float tolerance ) {

	return abs ( a.x - b.x ) <= tolerance && abs ( a.y - b.y ) <= tolerance && abs ( a.z - b.z ) <= tolerance && abs ( a.w - b.w ) <= tolerance;

}