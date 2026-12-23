#pragma once

namespace lathe {

	struct vector2 {

		float x = 0.0f;
		float y = 0.0f;

		constexpr vector2 operator + ( vector2 other ) const {

			return { x + other.x, y + other.y };

		}

		constexpr vector2 operator - ( vector2 other ) const {

			return { x - other.x, y - other.y };

		}

		constexpr vector2 operator * ( vector2 other ) const {

			return { x * other.x, y * other.y };

		}

		constexpr vector2 operator / ( vector2 other ) const {

			return { x / other.x, y / other.y };

		}

		constexpr vector2 operator * ( float amount ) const {

			return { x * amount, y * amount };

		}

		constexpr vector2 operator / ( float amount ) const {

			return { x / amount, y / amount };

		}

		constexpr vector2 operator - ( ) const {

			return { -x, -y };

		}

		constexpr vector2& operator += ( vector2 other ) {

			*this = *this + other;

			return *this;

		}

		constexpr vector2& operator -= ( vector2 other ) {

			*this = *this - other;

			return *this;

		}

		constexpr vector2& operator *= ( float amount ) {

			*this = *this * amount;

			return *this;

		}

		constexpr vector2& operator /= ( float amount ) {

			*this = *this / amount;

			return *this;

		}

		constexpr bool operator == ( vector2 other ) const {

			return x == other.x && y == other.y;

		}

		constexpr float dot ( vector2 other ) const {

			return x * other.x + y * other.y;

		}

		constexpr float cross ( vector2 other ) const {

			return x * other.y - y * other.x;

		}

		constexpr float length_squared ( ) const {

			return dot ( *this );

		}

		float length ( ) const {

			return __builtin_sqrtf ( length_squared ( ) );

		}

		float distance ( vector2 other ) const {

			return ( other - *this ).length ( );

		}

		constexpr float distance_squared ( vector2 other ) const {

			return ( other - *this ).length_squared ( );

		}

		vector2 normalized ( ) const {

			float size = length ( );

			return size > 0.0f ? *this / size : vector2 ( );

		}

		vector2 limited ( float most ) const {

			float size = length ( );

			return size > most && size > 0.0f ? *this * ( most / size ) : *this;

		}

		constexpr vector2 lerp ( vector2 to, float amount ) const {

			return *this + ( to - *this ) * amount;

		}

		vector2 toward ( vector2 to, float step ) const {

			vector2 way = to - *this;
			float size = way.length ( );

			return size <= step || size == 0.0f ? to : *this + way * ( step / size );

		}

		constexpr vector2 reflect ( vector2 normal ) const {

			return *this - normal * ( dot ( normal ) * ( 1.0f + 1.0f ) );

		}

		constexpr vector2 project ( vector2 onto ) const {

			float size = onto.length_squared ( );

			return size > 0.0f ? onto * ( dot ( onto ) / size ) : vector2 ( );

		}

		constexpr vector2 perpendicular ( ) const {

			return { -y, x };

		}

		constexpr vector2 smallest ( vector2 other ) const {

			return { x < other.x ? x : other.x, y < other.y ? y : other.y };

		}

		constexpr vector2 largest ( vector2 other ) const {

			return { x > other.x ? x : other.x, y > other.y ? y : other.y };

		}

		constexpr bool near ( vector2 other, float within ) const {

			return distance_squared ( other ) <= within * within;

		}

		float angle ( ) const;
		float angle ( vector2 other ) const;
		vector2 rotated ( float turn ) const;

	};

	constexpr vector2 operator * ( float amount, vector2 of ) {

		return of * amount;

	}

	struct vector3 {

		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;

		constexpr vector3 operator + ( vector3 other ) const {

			return { x + other.x, y + other.y, z + other.z };

		}

		constexpr vector3 operator - ( vector3 other ) const {

			return { x - other.x, y - other.y, z - other.z };

		}

		constexpr vector3 operator * ( vector3 other ) const {

			return { x * other.x, y * other.y, z * other.z };

		}

		constexpr vector3 operator / ( vector3 other ) const {

			return { x / other.x, y / other.y, z / other.z };

		}

		constexpr vector3 operator * ( float amount ) const {

			return { x * amount, y * amount, z * amount };

		}

		constexpr vector3 operator / ( float amount ) const {

			return { x / amount, y / amount, z / amount };

		}

		constexpr vector3 operator - ( ) const {

			return { -x, -y, -z };

		}

		constexpr vector3& operator += ( vector3 other ) {

			*this = *this + other;

			return *this;

		}

		constexpr vector3& operator -= ( vector3 other ) {

			*this = *this - other;

			return *this;

		}

		constexpr vector3& operator *= ( float amount ) {

			*this = *this * amount;

			return *this;

		}

		constexpr vector3& operator /= ( float amount ) {

			*this = *this / amount;

			return *this;

		}

		constexpr bool operator == ( vector3 other ) const {

			return x == other.x && y == other.y && z == other.z;

		}

		constexpr float dot ( vector3 other ) const {

			return x * other.x + y * other.y + z * other.z;

		}

		constexpr vector3 cross ( vector3 other ) const {

			return { y * other.z - z * other.y, z * other.x - x * other.z, x * other.y - y * other.x };

		}

		constexpr float length_squared ( ) const {

			return dot ( *this );

		}

		float length ( ) const {

			return __builtin_sqrtf ( length_squared ( ) );

		}

		float distance ( vector3 other ) const {

			return ( other - *this ).length ( );

		}

		constexpr float distance_squared ( vector3 other ) const {

			return ( other - *this ).length_squared ( );

		}

		float length_2d ( ) const {

			return __builtin_sqrtf ( x * x + z * z );

		}

		float distance_2d ( vector3 other ) const {

			return ( other - *this ).length_2d ( );

		}

		vector3 normalized ( ) const {

			float size = length ( );

			return size > 0.0f ? *this / size : vector3 ( );

		}

		vector3 limited ( float most ) const {

			float size = length ( );

			return size > most && size > 0.0f ? *this * ( most / size ) : *this;

		}

		constexpr vector3 lerp ( vector3 to, float amount ) const {

			return *this + ( to - *this ) * amount;

		}

		vector3 toward ( vector3 to, float step ) const {

			vector3 way = to - *this;
			float size = way.length ( );

			return size <= step || size == 0.0f ? to : *this + way * ( step / size );

		}

		constexpr vector3 reflect ( vector3 normal ) const {

			return *this - normal * ( dot ( normal ) * ( 1.0f + 1.0f ) );

		}

		constexpr vector3 project ( vector3 onto ) const {

			float size = onto.length_squared ( );

			return size > 0.0f ? onto * ( dot ( onto ) / size ) : vector3 ( );

		}

		constexpr vector3 smallest ( vector3 other ) const {

			return { x < other.x ? x : other.x, y < other.y ? y : other.y, z < other.z ? z : other.z };

		}

		constexpr vector3 largest ( vector3 other ) const {

			return { x > other.x ? x : other.x, y > other.y ? y : other.y, z > other.z ? z : other.z };

		}

		constexpr bool near ( vector3 other, float within ) const {

			return distance_squared ( other ) <= within * within;

		}

		float angle ( vector3 other ) const;

	};

	constexpr vector3 operator * ( float amount, vector3 of ) {

		return of * amount;

	}

	struct vector4 {

		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
		float w = 0.0f;

		constexpr vector4 operator + ( vector4 other ) const {

			return { x + other.x, y + other.y, z + other.z, w + other.w };

		}

		constexpr vector4 operator - ( vector4 other ) const {

			return { x - other.x, y - other.y, z - other.z, w - other.w };

		}

		constexpr vector4 operator * ( vector4 other ) const {

			return { x * other.x, y * other.y, z * other.z, w * other.w };

		}

		constexpr vector4 operator / ( vector4 other ) const {

			return { x / other.x, y / other.y, z / other.z, w / other.w };

		}

		constexpr vector4 operator * ( float amount ) const {

			return { x * amount, y * amount, z * amount, w * amount };

		}

		constexpr vector4 operator / ( float amount ) const {

			return { x / amount, y / amount, z / amount, w / amount };

		}

		constexpr vector4 operator - ( ) const {

			return { -x, -y, -z, -w };

		}

		constexpr vector4& operator += ( vector4 other ) {

			*this = *this + other;

			return *this;

		}

		constexpr vector4& operator -= ( vector4 other ) {

			*this = *this - other;

			return *this;

		}

		constexpr vector4& operator *= ( float amount ) {

			*this = *this * amount;

			return *this;

		}

		constexpr vector4& operator /= ( float amount ) {

			*this = *this / amount;

			return *this;

		}

		constexpr bool operator == ( vector4 other ) const {

			return x == other.x && y == other.y && z == other.z && w == other.w;

		}

		constexpr float dot ( vector4 other ) const {

			return x * other.x + y * other.y + z * other.z + w * other.w;

		}

		constexpr float length_squared ( ) const {

			return dot ( *this );

		}

		float length ( ) const {

			return __builtin_sqrtf ( length_squared ( ) );

		}

		float distance ( vector4 other ) const {

			return ( other - *this ).length ( );

		}

		constexpr float distance_squared ( vector4 other ) const {

			return ( other - *this ).length_squared ( );

		}

		vector4 normalized ( ) const {

			float size = length ( );

			return size > 0.0f ? *this / size : vector4 ( );

		}

		vector4 limited ( float most ) const {

			float size = length ( );

			return size > most && size > 0.0f ? *this * ( most / size ) : *this;

		}

		constexpr vector4 lerp ( vector4 to, float amount ) const {

			return *this + ( to - *this ) * amount;

		}

		vector4 toward ( vector4 to, float step ) const {

			vector4 way = to - *this;
			float size = way.length ( );

			return size <= step || size == 0.0f ? to : *this + way * ( step / size );

		}

		constexpr vector4 smallest ( vector4 other ) const {

			return { x < other.x ? x : other.x, y < other.y ? y : other.y, z < other.z ? z : other.z, w < other.w ? w : other.w };

		}

		constexpr vector4 largest ( vector4 other ) const {

			return { x > other.x ? x : other.x, y > other.y ? y : other.y, z > other.z ? z : other.z, w > other.w ? w : other.w };

		}

		constexpr bool near ( vector4 other, float within ) const {

			return distance_squared ( other ) <= within * within;

		}

	};

	constexpr vector4 operator * ( float amount, vector4 of ) {

		return of * amount;

	}

	struct vector2d {

		double x = 0.0;
		double y = 0.0;

		constexpr vector2d operator + ( vector2d other ) const {

			return { x + other.x, y + other.y };

		}

		constexpr vector2d operator - ( vector2d other ) const {

			return { x - other.x, y - other.y };

		}

		constexpr vector2d operator * ( vector2d other ) const {

			return { x * other.x, y * other.y };

		}

		constexpr vector2d operator / ( vector2d other ) const {

			return { x / other.x, y / other.y };

		}

		constexpr vector2d operator * ( double amount ) const {

			return { x * amount, y * amount };

		}

		constexpr vector2d operator / ( double amount ) const {

			return { x / amount, y / amount };

		}

		constexpr vector2d operator - ( ) const {

			return { -x, -y };

		}

		constexpr vector2d& operator += ( vector2d other ) {

			*this = *this + other;

			return *this;

		}

		constexpr vector2d& operator -= ( vector2d other ) {

			*this = *this - other;

			return *this;

		}

		constexpr vector2d& operator *= ( double amount ) {

			*this = *this * amount;

			return *this;

		}

		constexpr vector2d& operator /= ( double amount ) {

			*this = *this / amount;

			return *this;

		}

		constexpr bool operator == ( vector2d other ) const {

			return x == other.x && y == other.y;

		}

		constexpr double dot ( vector2d other ) const {

			return x * other.x + y * other.y;

		}

		constexpr double cross ( vector2d other ) const {

			return x * other.y - y * other.x;

		}

		constexpr double length_squared ( ) const {

			return dot ( *this );

		}

		double length ( ) const {

			return __builtin_sqrt ( length_squared ( ) );

		}

		double distance ( vector2d other ) const {

			return ( other - *this ).length ( );

		}

		constexpr double distance_squared ( vector2d other ) const {

			return ( other - *this ).length_squared ( );

		}

		vector2d normalized ( ) const {

			double size = length ( );

			return size > 0.0 ? *this / size : vector2d ( );

		}

		vector2d limited ( double most ) const {

			double size = length ( );

			return size > most && size > 0.0 ? *this * ( most / size ) : *this;

		}

		constexpr vector2d lerp ( vector2d to, double amount ) const {

			return *this + ( to - *this ) * amount;

		}

		vector2d toward ( vector2d to, double step ) const {

			vector2d way = to - *this;
			double size = way.length ( );

			return size <= step || size == 0.0 ? to : *this + way * ( step / size );

		}

		constexpr vector2d reflect ( vector2d normal ) const {

			return *this - normal * ( dot ( normal ) * ( 1.0 + 1.0 ) );

		}

		constexpr vector2d project ( vector2d onto ) const {

			double size = onto.length_squared ( );

			return size > 0.0 ? onto * ( dot ( onto ) / size ) : vector2d ( );

		}

		constexpr vector2d perpendicular ( ) const {

			return { -y, x };

		}

		constexpr vector2d smallest ( vector2d other ) const {

			return { x < other.x ? x : other.x, y < other.y ? y : other.y };

		}

		constexpr vector2d largest ( vector2d other ) const {

			return { x > other.x ? x : other.x, y > other.y ? y : other.y };

		}

		constexpr bool near ( vector2d other, double within ) const {

			return distance_squared ( other ) <= within * within;

		}

		constexpr vector2d operator + ( vector2 other ) const {

			return { x + other.x, y + other.y };

		}

		constexpr vector2d& operator += ( vector2 other ) {

			*this = *this + other;

			return *this;

		}

		constexpr vector2d operator - ( vector2 other ) const {

			return { x - other.x, y - other.y };

		}

		constexpr vector2d& operator -= ( vector2 other ) {

			*this = *this - other;

			return *this;

		}

		constexpr vector2 single ( ) const {

			return { static_cast < float > ( x ), static_cast < float > ( y ) };

		}

	};

	constexpr vector2d operator * ( double amount, vector2d of ) {

		return of * amount;

	}

	struct vector3d {

		double x = 0.0;
		double y = 0.0;
		double z = 0.0;

		constexpr vector3d operator + ( vector3d other ) const {

			return { x + other.x, y + other.y, z + other.z };

		}

		constexpr vector3d operator - ( vector3d other ) const {

			return { x - other.x, y - other.y, z - other.z };

		}

		constexpr vector3d operator * ( vector3d other ) const {

			return { x * other.x, y * other.y, z * other.z };

		}

		constexpr vector3d operator / ( vector3d other ) const {

			return { x / other.x, y / other.y, z / other.z };

		}

		constexpr vector3d operator * ( double amount ) const {

			return { x * amount, y * amount, z * amount };

		}

		constexpr vector3d operator / ( double amount ) const {

			return { x / amount, y / amount, z / amount };

		}

		constexpr vector3d operator - ( ) const {

			return { -x, -y, -z };

		}

		constexpr vector3d& operator += ( vector3d other ) {

			*this = *this + other;

			return *this;

		}

		constexpr vector3d& operator -= ( vector3d other ) {

			*this = *this - other;

			return *this;

		}

		constexpr vector3d& operator *= ( double amount ) {

			*this = *this * amount;

			return *this;

		}

		constexpr vector3d& operator /= ( double amount ) {

			*this = *this / amount;

			return *this;

		}

		constexpr bool operator == ( vector3d other ) const {

			return x == other.x && y == other.y && z == other.z;

		}

		constexpr double dot ( vector3d other ) const {

			return x * other.x + y * other.y + z * other.z;

		}

		constexpr vector3d cross ( vector3d other ) const {

			return { y * other.z - z * other.y, z * other.x - x * other.z, x * other.y - y * other.x };

		}

		constexpr double length_squared ( ) const {

			return dot ( *this );

		}

		double length ( ) const {

			return __builtin_sqrt ( length_squared ( ) );

		}

		double distance ( vector3d other ) const {

			return ( other - *this ).length ( );

		}

		constexpr double distance_squared ( vector3d other ) const {

			return ( other - *this ).length_squared ( );

		}

		double length_2d ( ) const {

			return __builtin_sqrt ( x * x + z * z );

		}

		double distance_2d ( vector3d other ) const {

			return ( other - *this ).length_2d ( );

		}

		vector3d normalized ( ) const {

			double size = length ( );

			return size > 0.0 ? *this / size : vector3d ( );

		}

		vector3d limited ( double most ) const {

			double size = length ( );

			return size > most && size > 0.0 ? *this * ( most / size ) : *this;

		}

		constexpr vector3d lerp ( vector3d to, double amount ) const {

			return *this + ( to - *this ) * amount;

		}

		vector3d toward ( vector3d to, double step ) const {

			vector3d way = to - *this;
			double size = way.length ( );

			return size <= step || size == 0.0 ? to : *this + way * ( step / size );

		}

		constexpr vector3d reflect ( vector3d normal ) const {

			return *this - normal * ( dot ( normal ) * ( 1.0 + 1.0 ) );

		}

		constexpr vector3d project ( vector3d onto ) const {

			double size = onto.length_squared ( );

			return size > 0.0 ? onto * ( dot ( onto ) / size ) : vector3d ( );

		}

		constexpr vector3d smallest ( vector3d other ) const {

			return { x < other.x ? x : other.x, y < other.y ? y : other.y, z < other.z ? z : other.z };

		}

		constexpr vector3d largest ( vector3d other ) const {

			return { x > other.x ? x : other.x, y > other.y ? y : other.y, z > other.z ? z : other.z };

		}

		constexpr bool near ( vector3d other, double within ) const {

			return distance_squared ( other ) <= within * within;

		}

		constexpr vector3d operator + ( vector3 other ) const {

			return { x + other.x, y + other.y, z + other.z };

		}

		constexpr vector3d& operator += ( vector3 other ) {

			*this = *this + other;

			return *this;

		}

		constexpr vector3d operator - ( vector3 other ) const {

			return { x - other.x, y - other.y, z - other.z };

		}

		constexpr vector3d& operator -= ( vector3 other ) {

			*this = *this - other;

			return *this;

		}

		constexpr vector3 single ( ) const {

			return { static_cast < float > ( x ), static_cast < float > ( y ), static_cast < float > ( z ) };

		}

	};

	constexpr vector3d operator * ( double amount, vector3d of ) {

		return of * amount;

	}

	struct quaternion {

		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
		float w = 1.0f;

		constexpr quaternion operator * ( quaternion b ) const {

			return {
				w * b.x + x * b.w + y * b.z - z * b.y,
				w * b.y - x * b.z + y * b.w + z * b.x,
				w * b.z + x * b.y - y * b.x + z * b.w,
				w * b.w - x * b.x - y * b.y - z * b.z
			};

		}

		constexpr quaternion& operator *= ( quaternion other ) {

			*this = *this * other;

			return *this;

		}

		constexpr vector3 operator * ( vector3 of ) const {

			vector3 axis = { x, y, z };
			vector3 twice = axis.cross ( of ) * 2.0f;

			return of + twice * w + axis.cross ( twice );

		}

		constexpr bool operator == ( quaternion other ) const {

			return x == other.x && y == other.y && z == other.z && w == other.w;

		}

		constexpr vector3 rotate ( vector3 of ) const {

			return *this * of;

		}

		constexpr float dot ( quaternion other ) const {

			return x * other.x + y * other.y + z * other.z + w * other.w;

		}

		float length ( ) const {

			return __builtin_sqrtf ( dot ( *this ) );

		}

		quaternion normalized ( ) const {

			float size = length ( );

			return size > 0.0f ? quaternion { x / size, y / size, z / size, w / size } : quaternion ( );

		}

		constexpr quaternion conjugate ( ) const {

			return { -x, -y, -z, w };

		}

		constexpr quaternion inverse ( ) const {

			float size = dot ( *this );

			return size > 0.0f ? quaternion { -x / size, -y / size, -z / size, w / size } : quaternion ( );

		}

		constexpr vector3 right ( ) const {

			return *this * vector3 { 1.0f, 0.0f, 0.0f };

		}

		constexpr vector3 up ( ) const {

			return *this * vector3 { 0.0f, 1.0f, 0.0f };

		}

		constexpr vector3 forward ( ) const {

			return *this * vector3 { 0.0f, 0.0f, -1.0f };

		}

		float angle ( quaternion other ) const;
		quaternion slerp ( quaternion to, float amount ) const;
		quaternion toward ( quaternion to, float step ) const;

	};

}