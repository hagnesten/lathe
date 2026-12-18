#include "stock/math/positions/positions.h"
#include "stock/math/scalar/scalar.h"

stock::vector2d stock::precise ( vector2 a ) {

	return { a.x, a.y };

}

stock::vector3d stock::precise ( vector3 a ) {

	return { a.x, a.y, a.z };

}

stock::vector2 stock::rough ( vector2d a ) {

	return { static_cast < float > ( a.x ), static_cast < float > ( a.y ) };

}

stock::vector3 stock::rough ( vector3d a ) {

	return { static_cast < float > ( a.x ), static_cast < float > ( a.y ), static_cast < float > ( a.z ) };

}

stock::vector3d stock::offset ( vector3d point, vector3 by ) {

	return { point.x + by.x, point.y + by.y, point.z + by.z };

}

stock::vector2d stock::offset ( vector2d point, vector2 by ) {

	return { point.x + by.x, point.y + by.y };

}

stock::vector3 stock::relative ( vector3d point, vector3d origin ) {

	return rough ( point - origin );

}

stock::vector2 stock::relative ( vector2d point, vector2d origin ) {

	return rough ( point - origin );

}

double stock::dot ( vector3d a, vector3d b ) {

	return a.x * b.x + a.y * b.y + a.z * b.z;

}

double stock::length ( vector3d a ) {

	return sqrt ( dot ( a, a ) );

}

double stock::distance ( vector3d a, vector3d b ) {

	return length ( a - b );

}

double stock::distance ( vector2d a, vector2d b ) {

	vector2d gap = a - b;

	return sqrt ( gap.x * gap.x + gap.y * gap.y );

}

stock::vector3d stock::normalize ( vector3d a ) {

	double size = length ( a );

	return size > 0.0 && is_finite ( size ) ? a * ( 1.0 / size ) : vector3d ( );

}

stock::vector3d stock::lerp ( vector3d a, vector3d b, double amount ) {

	return { lerp ( a.x, b.x, amount ), lerp ( a.y, b.y, amount ), lerp ( a.z, b.z, amount ) };

}

stock::vector3d stock::cross ( vector3d a, vector3d b ) {

	return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };

}

bool stock::near ( vector3d a, vector3d b, double tolerance ) {

	return abs ( a.x - b.x ) <= tolerance && abs ( a.y - b.y ) <= tolerance && abs ( a.z - b.z ) <= tolerance;

}