#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"

namespace stock {

	struct vector2d {

		double x = 0.0;
		double y = 0.0;

	};

	struct vector3d {

		double x = 0.0;
		double y = 0.0;
		double z = 0.0;

	};

	constexpr vector2d operator + ( vector2d a, vector2d b ) {

		return { a.x + b.x, a.y + b.y };

	}

	constexpr vector2d operator - ( vector2d a, vector2d b ) {

		return { a.x - b.x, a.y - b.y };

	}

	constexpr vector2d operator * ( vector2d a, double b ) {

		return { a.x * b, a.y * b };

	}

	constexpr bool operator == ( vector2d a, vector2d b ) {

		return a.x == b.x && a.y == b.y;

	}

	constexpr vector3d operator + ( vector3d a, vector3d b ) {

		return { a.x + b.x, a.y + b.y, a.z + b.z };

	}

	constexpr vector3d operator - ( vector3d a, vector3d b ) {

		return { a.x - b.x, a.y - b.y, a.z - b.z };

	}

	constexpr vector3d operator - ( vector3d a ) {

		return { -a.x, -a.y, -a.z };

	}

	constexpr vector3d operator * ( vector3d a, double b ) {

		return { a.x * b, a.y * b, a.z * b };

	}

	constexpr bool operator == ( vector3d a, vector3d b ) {

		return a.x == b.x && a.y == b.y && a.z == b.z;

	}

	vector2d precise ( vector2 a );

	vector3d precise ( vector3 a );

	vector2 rough ( vector2d a );

	vector3 rough ( vector3d a );

	vector3d offset ( vector3d point, vector3 by );

	vector2d offset ( vector2d point, vector2 by );

	vector3 relative ( vector3d point, vector3d origin );

	vector2 relative ( vector2d point, vector2d origin );

	double dot ( vector3d a, vector3d b );

	double length ( vector3d a );

	double distance ( vector3d a, vector3d b );

	double distance ( vector2d a, vector2d b );

	vector3d normalize ( vector3d a );

	vector3d lerp ( vector3d a, vector3d b, double amount );

	vector3d cross ( vector3d a, vector3d b );

	bool near ( vector3d a, vector3d b, double tolerance );

}