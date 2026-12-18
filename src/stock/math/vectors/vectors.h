#pragma once

#include "stock/essentials/integers/integers.h"

namespace stock {

	struct vector2 {

		float x = 0.0f;
		float y = 0.0f;

	};

	struct vector3 {

		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;

	};

	struct vector4 {

		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
		float w = 0.0f;

	};

	constexpr vector2 operator + ( vector2 a, vector2 b ) {

		return { a.x + b.x, a.y + b.y };

	}

	constexpr vector2 operator - ( vector2 a, vector2 b ) {

		return { a.x - b.x, a.y - b.y };

	}

	constexpr vector2 operator - ( vector2 a ) {

		return { -a.x, -a.y };

	}

	constexpr vector2 operator * ( vector2 a, vector2 b ) {

		return { a.x * b.x, a.y * b.y };

	}

	constexpr vector2 operator * ( vector2 a, float b ) {

		return { a.x * b, a.y * b };

	}

	constexpr vector2 operator * ( float a, vector2 b ) {

		return { a * b.x, a * b.y };

	}

	constexpr vector2 operator / ( vector2 a, float b ) {

		return { a.x / b, a.y / b };

	}

	constexpr bool operator == ( vector2 a, vector2 b ) {

		return a.x == b.x && a.y == b.y;

	}

	constexpr vector3 operator + ( vector3 a, vector3 b ) {

		return { a.x + b.x, a.y + b.y, a.z + b.z };

	}

	constexpr vector3 operator - ( vector3 a, vector3 b ) {

		return { a.x - b.x, a.y - b.y, a.z - b.z };

	}

	constexpr vector3 operator - ( vector3 a ) {

		return { -a.x, -a.y, -a.z };

	}

	constexpr vector3 operator * ( vector3 a, vector3 b ) {

		return { a.x * b.x, a.y * b.y, a.z * b.z };

	}

	constexpr vector3 operator * ( vector3 a, float b ) {

		return { a.x * b, a.y * b, a.z * b };

	}

	constexpr vector3 operator * ( float a, vector3 b ) {

		return { a * b.x, a * b.y, a * b.z };

	}

	constexpr vector3 operator / ( vector3 a, float b ) {

		return { a.x / b, a.y / b, a.z / b };

	}

	constexpr bool operator == ( vector3 a, vector3 b ) {

		return a.x == b.x && a.y == b.y && a.z == b.z;

	}

	constexpr vector4 operator + ( vector4 a, vector4 b ) {

		return { a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w };

	}

	constexpr vector4 operator - ( vector4 a, vector4 b ) {

		return { a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w };

	}

	constexpr vector4 operator - ( vector4 a ) {

		return { -a.x, -a.y, -a.z, -a.w };

	}

	constexpr vector4 operator * ( vector4 a, vector4 b ) {

		return { a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w };

	}

	constexpr vector4 operator * ( vector4 a, float b ) {

		return { a.x * b, a.y * b, a.z * b, a.w * b };

	}

	constexpr vector4 operator * ( float a, vector4 b ) {

		return { a * b.x, a * b.y, a * b.z, a * b.w };

	}

	constexpr vector4 operator / ( vector4 a, float b ) {

		return { a.x / b, a.y / b, a.z / b, a.w / b };

	}

	constexpr bool operator == ( vector4 a, vector4 b ) {

		return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;

	}

	constexpr vector3 widen ( vector2 a, float z ) {

		return { a.x, a.y, z };

	}

	constexpr vector4 widen ( vector3 a, float w ) {

		return { a.x, a.y, a.z, w };

	}

	constexpr vector2 narrow ( vector3 a ) {

		return { a.x, a.y };

	}

	constexpr vector3 narrow ( vector4 a ) {

		return { a.x, a.y, a.z };

	}

	constexpr float dot ( vector2 a, vector2 b ) {

		return a.x * b.x + a.y * b.y;

	}

	constexpr float dot ( vector3 a, vector3 b ) {

		return a.x * b.x + a.y * b.y + a.z * b.z;

	}

	constexpr float dot ( vector4 a, vector4 b ) {

		return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;

	}

	constexpr float cross ( vector2 a, vector2 b ) {

		return a.x * b.y - a.y * b.x;

	}

	constexpr vector3 cross ( vector3 a, vector3 b ) {

		return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };

	}

	inline float length ( vector2 a ) {

		return __builtin_sqrtf ( dot ( a, a ) );

	}

	inline float length ( vector3 a ) {

		return __builtin_sqrtf ( dot ( a, a ) );

	}

	inline float length ( vector4 a ) {

		return __builtin_sqrtf ( dot ( a, a ) );

	}

	constexpr float length_squared ( vector2 a ) {

		return dot ( a, a );

	}

	constexpr float length_squared ( vector3 a ) {

		return dot ( a, a );

	}

	float distance ( vector2 a, vector2 b );

	float distance ( vector3 a, vector3 b );

	vector2 normalize ( vector2 a );

	vector3 normalize ( vector3 a );

	vector4 normalize ( vector4 a );

	vector2 lerp ( vector2 a, vector2 b, float amount );

	vector3 lerp ( vector3 a, vector3 b, float amount );

	vector4 lerp ( vector4 a, vector4 b, float amount );

	vector2 min ( vector2 a, vector2 b );

	vector3 min ( vector3 a, vector3 b );

	vector2 max ( vector2 a, vector2 b );

	vector3 max ( vector3 a, vector3 b );

	vector3 abs ( vector3 a );

	vector2 perpendicular ( vector2 a );

	vector2 turn ( vector2 a, float angle );

	vector3 reflect ( vector3 a, vector3 normal );

	vector3 project ( vector3 a, vector3 onto );

	vector3 any_perpendicular ( vector3 a );

	float angle_between ( vector3 a, vector3 b );

	bool near ( vector2 a, vector2 b, float tolerance );

	bool near ( vector3 a, vector3 b, float tolerance );

	bool near ( vector4 a, vector4 b, float tolerance );

}