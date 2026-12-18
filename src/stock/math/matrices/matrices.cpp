#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

stock::matrix3 stock::operator * ( const matrix3& a, const matrix3& b ) {

	matrix3 made;

	for ( int32_t c = 0; c < 3; c++ )
		made.columns [ c ] = a * b.columns [ c ];

	return made;

}

stock::matrix3 stock::operator * ( const matrix3& m, float s ) {

	matrix3 made;

	for ( int32_t c = 0; c < 3; c++ )
		made.columns [ c ] = m.columns [ c ] * s;

	return made;

}

stock::matrix3 stock::operator + ( const matrix3& a, const matrix3& b ) {

	matrix3 made;

	for ( int32_t c = 0; c < 3; c++ )
		made.columns [ c ] = a.columns [ c ] + b.columns [ c ];

	return made;

}

stock::matrix3 stock::operator - ( const matrix3& a, const matrix3& b ) {

	matrix3 made;

	for ( int32_t c = 0; c < 3; c++ )
		made.columns [ c ] = a.columns [ c ] - b.columns [ c ];

	return made;

}

stock::matrix3 stock::diagonal ( vector3 values ) {

	matrix3 made;

	made.columns [ 0 ] = { values.x, 0.0f, 0.0f };
	made.columns [ 1 ] = { 0.0f, values.y, 0.0f };
	made.columns [ 2 ] = { 0.0f, 0.0f, values.z };

	return made;

}

stock::matrix3 stock::skew ( vector3 v ) {

	matrix3 made;

	made.columns [ 0 ] = { 0.0f, v.z, -v.y };
	made.columns [ 1 ] = { -v.z, 0.0f, v.x };
	made.columns [ 2 ] = { v.y, -v.x, 0.0f };

	return made;

}

stock::matrix3 stock::outer ( vector3 a, vector3 b ) {

	matrix3 made;

	made.columns [ 0 ] = a * b.x;
	made.columns [ 1 ] = a * b.y;
	made.columns [ 2 ] = a * b.z;

	return made;

}

stock::vector4 stock::operator * ( const matrix4& m, vector4 v ) {

	return m.columns [ 0 ] * v.x + m.columns [ 1 ] * v.y + m.columns [ 2 ] * v.z + m.columns [ 3 ] * v.w;

}

stock::matrix4 stock::operator * ( const matrix4& a, const matrix4& b ) {

	matrix4 made;

	for ( int32_t c = 0; c < 4; c++ )
		made.columns [ c ] = a * b.columns [ c ];

	return made;

}

float stock::matrix_at ( const matrix4& m, int32_t row, int32_t column ) {

	const vector4& at = m.columns [ column & 3 ];

	switch ( row & 3 ) {

		case 0: return at.x;
		case 1: return at.y;
		case 2: return at.z;
		default: return at.w;

	}

}

stock::vector4 stock::matrix_row ( const matrix4& m, int32_t row ) {

	return { matrix_at ( m, row, 0 ), matrix_at ( m, row, 1 ), matrix_at ( m, row, 2 ), matrix_at ( m, row, 3 ) };

}

stock::matrix3 stock::transpose ( const matrix3& m ) {

	matrix3 made;

	made.columns [ 0 ] = { m.columns [ 0 ].x, m.columns [ 1 ].x, m.columns [ 2 ].x };
	made.columns [ 1 ] = { m.columns [ 0 ].y, m.columns [ 1 ].y, m.columns [ 2 ].y };
	made.columns [ 2 ] = { m.columns [ 0 ].z, m.columns [ 1 ].z, m.columns [ 2 ].z };

	return made;

}

stock::matrix4 stock::transpose ( const matrix4& m ) {

	matrix4 made;

	for ( int32_t r = 0; r < 4; r++ )
		made.columns [ r ] = matrix_row ( m, r );

	return made;

}

float stock::determinant ( const matrix3& m ) {

	return dot ( m.columns [ 0 ], cross ( m.columns [ 1 ], m.columns [ 2 ] ) );

}

float stock::determinant ( const matrix4& m ) {

	double a [ 16 ] = { };

	for ( int32_t i = 0; i < 16; i++ )
		a [ i ] = matrix_at ( m, i % 4, i / 4 );

	double s0 = a [ 0 ] * a [ 5 ] - a [ 1 ] * a [ 4 ];
	double s1 = a [ 0 ] * a [ 6 ] - a [ 2 ] * a [ 4 ];
	double s2 = a [ 0 ] * a [ 7 ] - a [ 3 ] * a [ 4 ];
	double s3 = a [ 1 ] * a [ 6 ] - a [ 2 ] * a [ 5 ];
	double s4 = a [ 1 ] * a [ 7 ] - a [ 3 ] * a [ 5 ];
	double s5 = a [ 2 ] * a [ 7 ] - a [ 3 ] * a [ 6 ];
	double c5 = a [ 10 ] * a [ 15 ] - a [ 11 ] * a [ 14 ];
	double c4 = a [ 9 ] * a [ 15 ] - a [ 11 ] * a [ 13 ];
	double c3 = a [ 9 ] * a [ 14 ] - a [ 10 ] * a [ 13 ];
	double c2 = a [ 8 ] * a [ 15 ] - a [ 11 ] * a [ 12 ];
	double c1 = a [ 8 ] * a [ 14 ] - a [ 10 ] * a [ 12 ];
	double c0 = a [ 8 ] * a [ 13 ] - a [ 9 ] * a [ 12 ];

	return static_cast < float > ( s0 * c5 - s1 * c4 + s2 * c3 + s3 * c2 - s4 * c1 + s5 * c0 );

}

bool stock::invert ( const matrix3& m, matrix3& out ) {

	vector3 x = m.columns [ 0 ];
	vector3 y = m.columns [ 1 ];
	vector3 z = m.columns [ 2 ];
	double size = static_cast < double > ( x.x ) * ( static_cast < double > ( y.y ) * z.z - static_cast < double > ( z.y ) * y.z ) - static_cast < double > ( y.x ) * ( static_cast < double > ( x.y ) * z.z - static_cast < double > ( z.y ) * x.z ) + static_cast < double > ( z.x ) * ( static_cast < double > ( x.y ) * y.z - static_cast < double > ( y.y ) * x.z );

	if ( size == 0.0 || !is_finite ( size ) )
		return false;

	double inverse = 1.0 / size;

	auto cofactor = [ ] ( double a, double b, double c, double d ) {

		return a * d - b * c;

	};

	out.columns [ 0 ] = { static_cast < float > ( cofactor ( y.y, z.y, y.z, z.z ) * inverse ), static_cast < float > ( -cofactor ( x.y, z.y, x.z, z.z ) * inverse ), static_cast < float > ( cofactor ( x.y, y.y, x.z, y.z ) * inverse ) };
	out.columns [ 1 ] = { static_cast < float > ( -cofactor ( y.x, z.x, y.z, z.z ) * inverse ), static_cast < float > ( cofactor ( x.x, z.x, x.z, z.z ) * inverse ), static_cast < float > ( -cofactor ( x.x, y.x, x.z, y.z ) * inverse ) };
	out.columns [ 2 ] = { static_cast < float > ( cofactor ( y.x, z.x, y.y, z.y ) * inverse ), static_cast < float > ( -cofactor ( x.x, z.x, x.y, z.y ) * inverse ), static_cast < float > ( cofactor ( x.x, y.x, x.y, y.y ) * inverse ) };

	return true;

}

bool stock::invert ( const matrix4& m, matrix4& out ) {

	double a [ 16 ] = { };

	for ( int32_t i = 0; i < 16; i++ )
		a [ i ] = matrix_at ( m, i % 4, i / 4 );

	double s0 = a [ 0 ] * a [ 5 ] - a [ 1 ] * a [ 4 ];
	double s1 = a [ 0 ] * a [ 6 ] - a [ 2 ] * a [ 4 ];
	double s2 = a [ 0 ] * a [ 7 ] - a [ 3 ] * a [ 4 ];
	double s3 = a [ 1 ] * a [ 6 ] - a [ 2 ] * a [ 5 ];
	double s4 = a [ 1 ] * a [ 7 ] - a [ 3 ] * a [ 5 ];
	double s5 = a [ 2 ] * a [ 7 ] - a [ 3 ] * a [ 6 ];
	double c5 = a [ 10 ] * a [ 15 ] - a [ 11 ] * a [ 14 ];
	double c4 = a [ 9 ] * a [ 15 ] - a [ 11 ] * a [ 13 ];
	double c3 = a [ 9 ] * a [ 14 ] - a [ 10 ] * a [ 13 ];
	double c2 = a [ 8 ] * a [ 15 ] - a [ 11 ] * a [ 12 ];
	double c1 = a [ 8 ] * a [ 14 ] - a [ 10 ] * a [ 12 ];
	double c0 = a [ 8 ] * a [ 13 ] - a [ 9 ] * a [ 12 ];
	double size = s0 * c5 - s1 * c4 + s2 * c3 + s3 * c2 - s4 * c1 + s5 * c0;

	if ( size == 0.0 || !is_finite ( size ) )
		return false;

	double k = 1.0 / size;
	double b [ 16 ] = {

		( a [ 5 ] * c5 - a [ 6 ] * c4 + a [ 7 ] * c3 ) * k,
		( -a [ 1 ] * c5 + a [ 2 ] * c4 - a [ 3 ] * c3 ) * k,
		( a [ 13 ] * s5 - a [ 14 ] * s4 + a [ 15 ] * s3 ) * k,
		( -a [ 9 ] * s5 + a [ 10 ] * s4 - a [ 11 ] * s3 ) * k,
		( -a [ 4 ] * c5 + a [ 6 ] * c2 - a [ 7 ] * c1 ) * k,
		( a [ 0 ] * c5 - a [ 2 ] * c2 + a [ 3 ] * c1 ) * k,
		( -a [ 12 ] * s5 + a [ 14 ] * s2 - a [ 15 ] * s1 ) * k,
		( a [ 8 ] * s5 - a [ 10 ] * s2 + a [ 11 ] * s1 ) * k,
		( a [ 4 ] * c4 - a [ 5 ] * c2 + a [ 7 ] * c0 ) * k,
		( -a [ 0 ] * c4 + a [ 1 ] * c2 - a [ 3 ] * c0 ) * k,
		( a [ 12 ] * s4 - a [ 13 ] * s2 + a [ 15 ] * s0 ) * k,
		( -a [ 8 ] * s4 + a [ 9 ] * s2 - a [ 11 ] * s0 ) * k,
		( -a [ 4 ] * c3 + a [ 5 ] * c1 - a [ 6 ] * c0 ) * k,
		( a [ 0 ] * c3 - a [ 1 ] * c1 + a [ 2 ] * c0 ) * k,
		( -a [ 12 ] * s3 + a [ 13 ] * s1 - a [ 14 ] * s0 ) * k,
		( a [ 8 ] * s3 - a [ 9 ] * s1 + a [ 10 ] * s0 ) * k

	};

	for ( int32_t c = 0; c < 4; c++ )
		out.columns [ c ] = { static_cast < float > ( b [ c * 4 ] ), static_cast < float > ( b [ c * 4 + 1 ] ), static_cast < float > ( b [ c * 4 + 2 ] ), static_cast < float > ( b [ c * 4 + 3 ] ) };

	return true;

}

bool stock::invert_affine ( const matrix4& m, matrix4& out ) {

	matrix3 turned;

	if ( !invert ( upper ( m ), turned ) )
		return false;

	vector3 moved = turned * narrow ( m.columns [ 3 ] );

	out = widen ( turned );
	out.columns [ 3 ] = { -moved.x, -moved.y, -moved.z, 1.0f };

	return true;

}

stock::matrix3 stock::upper ( const matrix4& m ) {

	matrix3 made;

	for ( int32_t c = 0; c < 3; c++ )
		made.columns [ c ] = narrow ( m.columns [ c ] );

	return made;

}

stock::matrix4 stock::widen ( const matrix3& m ) {

	matrix4 made;

	for ( int32_t c = 0; c < 3; c++ )
		made.columns [ c ] = widen ( m.columns [ c ], 0.0f );

	return made;

}

bool stock::normal_matrix ( const matrix4& m, matrix3& out ) {

	matrix3 turned;

	if ( !invert ( upper ( m ), turned ) )
		return false;

	out = transpose ( turned );

	return true;

}

stock::matrix4 stock::translation ( vector3 offset ) {

	matrix4 made;

	made.columns [ 3 ] = widen ( offset, 1.0f );

	return made;

}

stock::matrix4 stock::scaling ( vector3 size ) {

	matrix4 made;

	made.columns [ 0 ].x = size.x;
	made.columns [ 1 ].y = size.y;
	made.columns [ 2 ].z = size.z;

	return made;

}

stock::matrix4 stock::rotation_x ( float angle ) {

	matrix4 made;
	float s = 0.0f;
	float c = 0.0f;

	sin_cos ( angle, s, c );
	made.columns [ 1 ] = { 0.0f, c, s, 0.0f };
	made.columns [ 2 ] = { 0.0f, -s, c, 0.0f };

	return made;

}

stock::matrix4 stock::rotation_y ( float angle ) {

	matrix4 made;
	float s = 0.0f;
	float c = 0.0f;

	sin_cos ( angle, s, c );
	made.columns [ 0 ] = { c, 0.0f, -s, 0.0f };
	made.columns [ 2 ] = { s, 0.0f, c, 0.0f };

	return made;

}

stock::matrix4 stock::rotation_z ( float angle ) {

	matrix4 made;
	float s = 0.0f;
	float c = 0.0f;

	sin_cos ( angle, s, c );
	made.columns [ 0 ] = { c, s, 0.0f, 0.0f };
	made.columns [ 1 ] = { -s, c, 0.0f, 0.0f };

	return made;

}

stock::vector3 stock::transform_point ( const matrix4& m, vector3 point ) {

	return narrow ( m * widen ( point, 1.0f ) );

}

stock::vector3 stock::transform_vector ( const matrix4& m, vector3 direction ) {

	return narrow ( m * widen ( direction, 0.0f ) );

}

stock::vector3 stock::project_point ( const matrix4& m, vector3 point ) {

	vector4 clip = m * widen ( point, 1.0f );

	return clip.w != 0.0f ? narrow ( clip ) / clip.w : narrow ( clip );

}

stock::matrix4 stock::look_at ( vector3 eye, vector3 target, vector3 up ) {

	vector3 forward = normalize ( target - eye );
	vector3 side = normalize ( cross ( forward, up ) );

	if ( length_squared ( side ) == 0.0f )
		side = any_perpendicular ( forward );

	vector3 above = cross ( side, forward );
	matrix4 made;

	made.columns [ 0 ] = { side.x, above.x, -forward.x, 0.0f };
	made.columns [ 1 ] = { side.y, above.y, -forward.y, 0.0f };
	made.columns [ 2 ] = { side.z, above.z, -forward.z, 0.0f };
	made.columns [ 3 ] = { -dot ( side, eye ), -dot ( above, eye ), dot ( forward, eye ), 1.0f };

	return made;

}

stock::matrix4 stock::perspective ( float field_y, float aspect, float near, float far ) {

	float focal = 1.0f / tan ( field_y * 0.5f );
	matrix4 made;

	made.columns [ 0 ] = { focal / aspect, 0.0f, 0.0f, 0.0f };
	made.columns [ 1 ] = { 0.0f, focal, 0.0f, 0.0f };
	made.columns [ 2 ] = { 0.0f, 0.0f, near / ( far - near ), -1.0f };
	made.columns [ 3 ] = { 0.0f, 0.0f, near * far / ( far - near ), 0.0f };

	return made;

}

stock::matrix4 stock::perspective_infinite ( float field_y, float aspect, float near ) {

	float focal = 1.0f / tan ( field_y * 0.5f );
	matrix4 made;

	made.columns [ 0 ] = { focal / aspect, 0.0f, 0.0f, 0.0f };
	made.columns [ 1 ] = { 0.0f, focal, 0.0f, 0.0f };
	made.columns [ 2 ] = { 0.0f, 0.0f, 0.0f, -1.0f };
	made.columns [ 3 ] = { 0.0f, 0.0f, near, 0.0f };

	return made;

}

stock::matrix4 stock::perspective_standard ( float field_y, float aspect, float near, float far ) {

	float focal = 1.0f / tan ( field_y * 0.5f );
	matrix4 made;

	made.columns [ 0 ] = { focal / aspect, 0.0f, 0.0f, 0.0f };
	made.columns [ 1 ] = { 0.0f, focal, 0.0f, 0.0f };
	made.columns [ 2 ] = { 0.0f, 0.0f, far / ( near - far ), -1.0f };
	made.columns [ 3 ] = { 0.0f, 0.0f, near * far / ( near - far ), 0.0f };

	return made;

}

stock::matrix4 stock::orthographic ( float left, float right, float bottom, float top, float near, float far ) {

	matrix4 made;

	made.columns [ 0 ] = { 2.0f / ( right - left ), 0.0f, 0.0f, 0.0f };
	made.columns [ 1 ] = { 0.0f, 2.0f / ( top - bottom ), 0.0f, 0.0f };
	made.columns [ 2 ] = { 0.0f, 0.0f, 1.0f / ( far - near ), 0.0f };
	made.columns [ 3 ] = { -( right + left ) / ( right - left ), -( top + bottom ) / ( top - bottom ), far / ( far - near ), 1.0f };

	return made;

}

stock::matrix4 stock::orthographic_standard ( float left, float right, float bottom, float top, float near, float far ) {

	matrix4 made = orthographic ( left, right, bottom, top, near, far );

	made.columns [ 2 ].z = -1.0f / ( far - near );
	made.columns [ 3 ].z = -near / ( far - near );

	return made;

}

bool stock::near ( const matrix4& a, const matrix4& b, float tolerance ) {

	for ( int32_t c = 0; c < 4; c++ )
		if ( !near ( a.columns [ c ], b.columns [ c ], tolerance ) )
			return false;

	return true;

}