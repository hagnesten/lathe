#include "physics/geometry/distance/distance.h"
#include "stock/math/scalar/scalar.h"

int32_t physics::distance_support ( const proxy& of, stock::vector3 direction ) {

	int32_t best = 0;
	float most = -FRAMES_HUGE;

	for ( int32_t i = 0; i < of.count; i++ ) {

		float along = stock::dot ( of.points [ i ], direction );

		if ( along > most ) {

			most = along;
			best = i;

		}

	}

	return best;

}

void physics::distance_keep ( simplex& shape, int32_t first, int32_t second, int32_t third, float w0, float w1, float w2 ) {

	simplex made;
	const int32_t picks [ 3 ] = { first, second, third };
	const float weights [ 3 ] = { w0, w1, w2 };

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( picks [ i ] < 0 )
			continue;

		made.corners [ made.count ] = shape.corners [ picks [ i ] ];
		made.corners [ made.count ].weight = weights [ i ];
		made.count++;

	}

	shape = made;

}

void physics::distance_segment ( simplex& shape ) {

	stock::vector3 a = shape.corners [ 0 ].w;
	stock::vector3 b = shape.corners [ 1 ].w;
	stock::vector3 ab = b - a;
	float size = stock::dot ( ab, ab );

	if ( !( size > FRAMES_TINY ) ) {

		distance_keep ( shape, 0, -1, -1, 1.0f, 0.0f, 0.0f );

		return;

	}

	float t = stock::dot ( -a, ab ) / size;

	if ( t <= 0.0f )
		distance_keep ( shape, 0, -1, -1, 1.0f, 0.0f, 0.0f );
	else if ( t >= 1.0f )
		distance_keep ( shape, 1, -1, -1, 1.0f, 0.0f, 0.0f );
	else
		distance_keep ( shape, 0, 1, -1, 1.0f - t, t, 0.0f );

}

void physics::distance_triangle ( simplex& shape ) {

	stock::vector3 a = shape.corners [ 0 ].w;
	stock::vector3 b = shape.corners [ 1 ].w;
	stock::vector3 c = shape.corners [ 2 ].w;
	stock::vector3 ab = b - a;
	stock::vector3 ac = c - a;
	float d1 = stock::dot ( ab, -a );
	float d2 = stock::dot ( ac, -a );

	if ( d1 <= 0.0f && d2 <= 0.0f ) {

		distance_keep ( shape, 0, -1, -1, 1.0f, 0.0f, 0.0f );

		return;

	}

	float d3 = stock::dot ( ab, -b );
	float d4 = stock::dot ( ac, -b );

	if ( d3 >= 0.0f && d4 <= d3 ) {

		distance_keep ( shape, 1, -1, -1, 1.0f, 0.0f, 0.0f );

		return;

	}

	float vc = d1 * d4 - d3 * d2;

	if ( vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f ) {

		float v = d1 / ( d1 - d3 );

		distance_keep ( shape, 0, 1, -1, 1.0f - v, v, 0.0f );

		return;

	}

	float d5 = stock::dot ( ab, -c );
	float d6 = stock::dot ( ac, -c );

	if ( d6 >= 0.0f && d5 <= d6 ) {

		distance_keep ( shape, 2, -1, -1, 1.0f, 0.0f, 0.0f );

		return;

	}

	float vb = d5 * d2 - d1 * d6;

	if ( vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f ) {

		float w = d2 / ( d2 - d6 );

		distance_keep ( shape, 0, 2, -1, 1.0f - w, w, 0.0f );

		return;

	}

	float va = d3 * d6 - d5 * d4;

	if ( va <= 0.0f && d4 - d3 >= 0.0f && d5 - d6 >= 0.0f ) {

		float w = ( d4 - d3 ) / ( ( d4 - d3 ) + ( d5 - d6 ) );

		distance_keep ( shape, 1, 2, -1, 1.0f - w, w, 0.0f );

		return;

	}

	float total = va + vb + vc;

	if ( !( total > FRAMES_TINY ) ) {

		distance_keep ( shape, 0, 1, -1, 0.5f, 0.5f, 0.0f );
		distance_segment ( shape );

		return;

	}

	float v = vb / total;
	float w = vc / total;

	distance_keep ( shape, 0, 1, 2, 1.0f - v - w, v, w );

}

bool physics::distance_tetrahedron ( simplex& shape ) {

	const int32_t faces [ 4 ] [ 4 ] = { { 0, 1, 2, 3 }, { 0, 2, 3, 1 }, { 0, 3, 1, 2 }, { 1, 3, 2, 0 } };
	simplex best;
	float nearest = FRAMES_HUGE;
	bool outside = false;

	for ( int32_t f = 0; f < 4; f++ ) {

		stock::vector3 a = shape.corners [ faces [ f ] [ 0 ] ].w;
		stock::vector3 b = shape.corners [ faces [ f ] [ 1 ] ].w;
		stock::vector3 c = shape.corners [ faces [ f ] [ 2 ] ].w;
		stock::vector3 d = shape.corners [ faces [ f ] [ 3 ] ].w;
		stock::vector3 normal = stock::cross ( b - a, c - a );
		float origin_side = stock::dot ( -a, normal );
		float other_side = stock::dot ( d - a, normal );
		bool flat = other_side * other_side <= 1.0e-12f * stock::dot ( normal, normal ) * stock::dot ( d - a, d - a );

		if ( !flat && origin_side * other_side >= 0.0f )
			continue;

		simplex part;

		part.count = 3;
		part.corners [ 0 ] = shape.corners [ faces [ f ] [ 0 ] ];
		part.corners [ 1 ] = shape.corners [ faces [ f ] [ 1 ] ];
		part.corners [ 2 ] = shape.corners [ faces [ f ] [ 2 ] ];
		distance_triangle ( part );

		stock::vector3 point = distance_closest ( part );
		float size = stock::dot ( point, point );

		if ( !outside || size < nearest ) {

			nearest = size;
			best = part;
			outside = true;

		}

	}

	if ( !outside )
		return false;

	shape = best;

	return true;

}

bool physics::distance_reduce ( simplex& shape ) {

	switch ( shape.count ) {

		case 1:
			shape.corners [ 0 ].weight = 1.0f;
			return true;

		case 2:
			distance_segment ( shape );
			return true;

		case 3:
			distance_triangle ( shape );
			return true;

		default:
			return distance_tetrahedron ( shape );

	}

}

stock::vector3 physics::distance_closest ( const simplex& shape ) {

	stock::vector3 point;

	if ( shape.count == 3 ) {

		stock::vector3 a = shape.corners [ 0 ].w;
		stock::vector3 across = stock::cross ( shape.corners [ 1 ].w - a, shape.corners [ 2 ].w - a );
		float size = stock::dot ( across, across );

		if ( size > FRAMES_TINY )
			return across * ( stock::dot ( a, across ) / size );

	}

	for ( int32_t i = 0; i < shape.count; i++ )
		point = point + shape.corners [ i ].w * shape.corners [ i ].weight;

	return point;

}

physics::distance_result physics::distance_between ( const proxy& a, const proxy& b, const pose& b_to_a ) {

	distance_result result;
	simplex shape;
	stock::quaternion back = stock::conjugate ( b_to_a.rotation );

	if ( a.count <= 0 || b.count <= 0 )
		return result;

	shape.count = 1;
	shape.corners [ 0 ].a = a.points [ 0 ];
	shape.corners [ 0 ].b = pose_point ( b_to_a, b.points [ 0 ] );
	shape.corners [ 0 ].w = shape.corners [ 0 ].a - shape.corners [ 0 ].b;
	shape.corners [ 0 ].weight = 1.0f;

	for ( int32_t round = 0; round < DISTANCE_ROUNDS; round++ ) {

		result.rounds++;

		if ( !distance_reduce ( shape ) ) {

			result.overlap = true;

			break;

		}

		stock::vector3 closest = distance_closest ( shape );
		float size = stock::dot ( closest, closest );

		float extent = 0.0f;

		for ( int32_t i = 0; i < shape.count; i++ )
			extent = stock::max ( extent, stock::dot ( shape.corners [ i ].w, shape.corners [ i ].w ) );

		if ( size < stock::max ( DISTANCE_NOTHING, DISTANCE_ROUNDING * extent ) ) {

			result.overlap = true;

			break;

		}

		int32_t index_a = distance_support ( a, -closest );
		int32_t index_b = distance_support ( b, stock::rotate ( back, closest ) );
		bool seen = false;

		for ( int32_t i = 0; i < shape.count; i++ )
			seen = seen || ( shape.corners [ i ].index_a == index_a && shape.corners [ i ].index_b == index_b );

		if ( seen )
			break;

		simplex_corner added;

		added.a = a.points [ index_a ];
		added.b = pose_point ( b_to_a, b.points [ index_b ] );
		added.w = added.a - added.b;
		added.index_a = index_a;
		added.index_b = index_b;

		if ( size - stock::dot ( closest, added.w ) <= DISTANCE_PROGRESS * size )
			break;

		shape.corners [ shape.count++ ] = added;

	}

	stock::vector3 on_a;
	stock::vector3 on_b;

	for ( int32_t i = 0; i < shape.count; i++ ) {

		on_a = on_a + shape.corners [ i ].a * shape.corners [ i ].weight;
		on_b = on_b + shape.corners [ i ].b * shape.corners [ i ].weight;

	}

	if ( result.overlap ) {

		result.point_a = on_a;
		result.point_b = on_b;
		result.distance = -( a.radius + b.radius );

		return result;

	}

	stock::vector3 apart = on_b - on_a;
	float length = stock::length ( apart );

	result.normal = length > 0.0f ? apart / length : stock::vector3 { 0.0f, 1.0f, 0.0f };
	result.point_a = on_a + result.normal * a.radius;
	result.point_b = on_b - result.normal * b.radius;
	result.distance = length - a.radius - b.radius;

	return result;

}