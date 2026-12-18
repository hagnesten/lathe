#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"

namespace stock {

	struct matrix3 {

		vector3 columns [ 3 ] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };

	};

	struct matrix4 {

		vector4 columns [ 4 ] = { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 1.0f } };

	};

	constexpr vector3 operator * ( const matrix3& m, vector3 v ) {

		return m.columns [ 0 ] * v.x + m.columns [ 1 ] * v.y + m.columns [ 2 ] * v.z;

	}

	matrix3 operator * ( const matrix3& a, const matrix3& b );

	matrix3 operator * ( const matrix3& m, float s );

	matrix3 operator + ( const matrix3& a, const matrix3& b );

	matrix3 operator - ( const matrix3& a, const matrix3& b );

	matrix3 diagonal ( vector3 values );

	matrix3 skew ( vector3 v );

	matrix3 outer ( vector3 a, vector3 b );

	vector4 operator * ( const matrix4& m, vector4 v );

	matrix4 operator * ( const matrix4& a, const matrix4& b );

	float matrix_at ( const matrix4& m, int32_t row, int32_t column );

	vector4 matrix_row ( const matrix4& m, int32_t row );

	matrix3 transpose ( const matrix3& m );

	matrix4 transpose ( const matrix4& m );

	float determinant ( const matrix3& m );

	float determinant ( const matrix4& m );

	bool invert ( const matrix3& m, matrix3& out );

	bool invert ( const matrix4& m, matrix4& out );

	bool invert_affine ( const matrix4& m, matrix4& out );

	matrix3 upper ( const matrix4& m );

	matrix4 widen ( const matrix3& m );

	bool normal_matrix ( const matrix4& m, matrix3& out );

	matrix4 translation ( vector3 offset );

	matrix4 scaling ( vector3 size );

	matrix4 rotation_x ( float angle );

	matrix4 rotation_y ( float angle );

	matrix4 rotation_z ( float angle );

	vector3 transform_point ( const matrix4& m, vector3 point );

	vector3 transform_vector ( const matrix4& m, vector3 direction );

	vector3 project_point ( const matrix4& m, vector3 point );

	matrix4 look_at ( vector3 eye, vector3 target, vector3 up );

	matrix4 perspective ( float field_y, float aspect, float near, float far );

	matrix4 perspective_infinite ( float field_y, float aspect, float near );

	matrix4 perspective_standard ( float field_y, float aspect, float near, float far );

	matrix4 orthographic ( float left, float right, float bottom, float top, float near, float far );

	matrix4 orthographic_standard ( float left, float right, float bottom, float top, float near, float far );

	bool near ( const matrix4& a, const matrix4& b, float tolerance );

}