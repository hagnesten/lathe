#include "animation/affine/affine.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"

float animation::affine_turn ( const stock::quaternion& rotation ) {

	return 2.0f * stock::atan2 ( rotation.z, rotation.w );

}

animation::affine_2d animation::affine_make ( double x, double y, float angle, float scale_x, float scale_y ) {

	affine_2d made;
	float c = stock::cos ( angle );
	float s = stock::sin ( angle );

	made.m [ 0 ] = c * scale_x;
	made.m [ 1 ] = s * scale_x;
	made.m [ 2 ] = -s * scale_y;
	made.m [ 3 ] = c * scale_y;
	made.x = x;
	made.y = y;

	return made;

}

animation::affine_2d animation::affine_placed ( const world::placed_transform& placed ) {

	return affine_make ( placed.position.x, placed.position.y, affine_turn ( placed.rotation ), placed.scale.x, placed.scale.y );

}

animation::affine_2d animation::affine_then ( const affine_2d& outer, const affine_2d& inner ) {

	affine_2d made;

	made.m [ 0 ] = outer.m [ 0 ] * inner.m [ 0 ] + outer.m [ 2 ] * inner.m [ 1 ];
	made.m [ 1 ] = outer.m [ 1 ] * inner.m [ 0 ] + outer.m [ 3 ] * inner.m [ 1 ];
	made.m [ 2 ] = outer.m [ 0 ] * inner.m [ 2 ] + outer.m [ 2 ] * inner.m [ 3 ];
	made.m [ 3 ] = outer.m [ 1 ] * inner.m [ 2 ] + outer.m [ 3 ] * inner.m [ 3 ];
	affine_point ( outer, inner.x, inner.y, made.x, made.y );

	return made;

}

bool animation::affine_invert ( const affine_2d& of, affine_2d& out ) {

	float determinant = of.m [ 0 ] * of.m [ 3 ] - of.m [ 2 ] * of.m [ 1 ];

	if ( !( stock::abs ( determinant ) > 1.0e-12f ) || !stock::is_finite ( determinant ) )
		return false;

	float inverse = 1.0f / determinant;

	out.m [ 0 ] = of.m [ 3 ] * inverse;
	out.m [ 1 ] = -of.m [ 1 ] * inverse;
	out.m [ 2 ] = -of.m [ 2 ] * inverse;
	out.m [ 3 ] = of.m [ 0 ] * inverse;
	out.x = -( static_cast < double > ( out.m [ 0 ] ) * of.x + static_cast < double > ( out.m [ 2 ] ) * of.y );
	out.y = -( static_cast < double > ( out.m [ 1 ] ) * of.x + static_cast < double > ( out.m [ 3 ] ) * of.y );

	return true;

}

void animation::affine_point ( const affine_2d& by, double x, double y, double& out_x, double& out_y ) {

	double across = static_cast < double > ( by.m [ 0 ] ) * x + static_cast < double > ( by.m [ 2 ] ) * y;
	double up = static_cast < double > ( by.m [ 1 ] ) * x + static_cast < double > ( by.m [ 3 ] ) * y;

	out_x = by.x + across;
	out_y = by.y + up;

}

void animation::affine_relative ( const affine_2d& by, float x, float y, float& out_x, float& out_y ) {

	float across = by.m [ 0 ] * x + by.m [ 2 ] * y;
	float up = by.m [ 1 ] * x + by.m [ 3 ] * y;

	out_x = across;
	out_y = up;

}

float animation::affine_wrap ( float angle ) {

	const float half = 3.14159265358979323846f;

	if ( !stock::is_finite ( angle ) )
		return 0.0f;

	if ( angle > -half && angle <= half )
		return angle;

	return stock::wrap ( angle, -half, half );

}