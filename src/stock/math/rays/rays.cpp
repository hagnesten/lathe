#include "stock/math/rays/rays.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void stock::ray_box::hold ( vector3 point ) {

	low = { min ( low.x, point.x ), min ( low.y, point.y ), min ( low.z, point.z ) };
	high = { max ( high.x, point.x ), max ( high.y, point.y ), max ( high.z, point.z ) };

}

void stock::ray_box::hold ( const ray_box& other ) {

	low = { min ( low.x, other.low.x ), min ( low.y, other.low.y ), min ( low.z, other.low.z ) };
	high = { max ( high.x, other.high.x ), max ( high.y, other.high.y ), max ( high.z, other.high.z ) };

}

float stock::ray_box::area ( ) const {

	vector3 size = high - low;

	return size.x < 0.0f ? 0.0f : size.x * size.y + size.y * size.z + size.z * size.x;

}

float stock::rays_axis ( vector3 of, int32_t axis ) {

	return axis == 0 ? of.x : axis == 1 ? of.y : of.z;

}

int32_t stock::rays_bin ( const ray_cut& cut, vector3 middle ) {

	return clamp ( static_cast < int32_t > ( ( rays_axis ( middle, cut.axis ) - cut.low ) / cut.wide * RAYS_BINS ), 0, RAYS_BINS - 1 );

}

stock::ray_cut stock::rays_cut ( const list < ray_box >& boxes, const list < int32_t >& order, const ray_part& part ) {

	ray_box middles;
	ray_cut best;

	for ( int32_t i = 0; i < part.count; i++ ) {

		const ray_box& box = boxes [ order [ part.first + i ] ];

		middles.hold ( ( box.low + box.high ) * 0.5f );

	}

	for ( int32_t axis = 0; axis < 3; axis++ ) {

		ray_box holds [ RAYS_BINS ];
		int32_t counts [ RAYS_BINS ] = { };
		float after [ RAYS_BINS ] = { };
		ray_cut cut;
		ray_box grown;
		int32_t held = 0;

		cut.axis = axis;
		cut.low = rays_axis ( middles.low, axis );
		cut.wide = rays_axis ( middles.high, axis ) - cut.low;

		if ( cut.wide <= 0.0f )
			continue;

		for ( int32_t i = 0; i < part.count; i++ ) {

			const ray_box& box = boxes [ order [ part.first + i ] ];
			int32_t bin = rays_bin ( cut, ( box.low + box.high ) * 0.5f );

			holds [ bin ].hold ( box );
			counts [ bin ]++;

		}

		for ( int32_t bin = RAYS_BINS - 1; bin > 0; bin-- ) {

			grown.hold ( holds [ bin ] );
			held += counts [ bin ];
			after [ bin ] = grown.area ( ) * static_cast < float > ( held );

		}

		grown = ray_box ( );
		held = 0;

		for ( int32_t bin = 1; bin < RAYS_BINS; bin++ ) {

			grown.hold ( holds [ bin - 1 ] );
			held += counts [ bin - 1 ];
			cut.bin = bin;
			cut.cost = grown.area ( ) * static_cast < float > ( held ) + after [ bin ];

			if ( held > 0 && held < part.count && ( best.axis < 0 || cut.cost < best.cost ) )
				best = cut;

		}

	}

	return best;

}

int32_t stock::rays_split ( const list < ray_box >& boxes, list < int32_t >& order, const ray_part& part ) {

	ray_cut cut = part.depth < RAYS_EVEN_DEPTH ? rays_cut ( boxes, order, part ) : ray_cut ( );
	int32_t left = part.first;

	if ( cut.axis < 0 )
		return part.count / 2;

	for ( int32_t i = part.first; i < part.first + part.count; i++ ) {

		const ray_box& box = boxes [ order [ i ] ];

		if ( rays_bin ( cut, ( box.low + box.high ) * 0.5f ) < cut.bin )
			swap ( order [ i ], order [ left++ ] );

	}

	return left - part.first;

}

void stock::rays_build ( const list < vector3 >& points, const list < ray_triangle >& triangles, ray_tree& out ) {

	list < ray_box > boxes;
	list < ray_part > waiting;

	out.nodes.clear ( );
	out.order.clear ( );

	if ( triangles.empty ( ) )
		return;

	for ( int32_t i = 0; i < triangles.count ( ); i++ ) {

		ray_box box;

		for ( int32_t corner : triangles [ i ].corners )
			box.hold ( points [ corner ] );

		boxes.push ( box );
		out.order.push ( i );

	}

	out.nodes.push ( ray_node ( ) );
	waiting.push ( { 0, 0, triangles.count ( ), 0 } );

	while ( !waiting.empty ( ) ) {

		ray_part part = waiting.back ( );
		ray_box box;

		waiting.pop ( );

		for ( int32_t i = 0; i < part.count; i++ )
			box.hold ( boxes [ out.order [ part.first + i ] ] );

		out.nodes [ part.node ].box = box;

		if ( part.count <= RAYS_LEAF ) {

			out.nodes [ part.node ].first = part.first;
			out.nodes [ part.node ].count = part.count;

			continue;

		}

		int32_t left = rays_split ( boxes, out.order, part );
		int32_t first = out.nodes.count ( );

		out.nodes [ part.node ].first = first;
		out.nodes.push ( ray_node ( ) );
		out.nodes.push ( ray_node ( ) );
		waiting.push ( { first, part.first, left, part.depth + 1 } );
		waiting.push ( { first + 1, part.first + left, part.count - left, part.depth + 1 } );

	}

}

bool stock::rays_box ( const ray_box& box, vector3 from, vector3 inverse, float reach, float& near ) {

	float enters = 0.0f;
	float leaves = reach;

	for ( int32_t axis = 0; axis < 3; axis++ ) {

		float start = rays_axis ( from, axis );
		float slope = rays_axis ( inverse, axis );
		float a = ( rays_axis ( box.low, axis ) - start ) * slope;
		float b = ( rays_axis ( box.high, axis ) - start ) * slope;

		if ( a > b )
			swap ( a, b );

		enters = a > enters ? a : enters;
		leaves = b < leaves ? b : leaves;

	}

	near = enters;

	return enters <= leaves * 1.000001f;

}

bool stock::rays_touch ( const list < vector3 >& points, const ray_triangle& one, vector3 from, vector3 way, ray_hit& hit ) {

	vector3 corner = points [ one.corners [ 0 ] ];
	vector3 across = points [ one.corners [ 1 ] ] - corner;
	vector3 up = points [ one.corners [ 2 ] ] - corner;
	vector3 side = cross ( way, up );
	float facing = dot ( across, side );

	if ( facing == 0.0f )
		return false;

	vector3 gap = from - corner;
	vector3 turned = cross ( gap, across );
	float u = dot ( gap, side ) / facing;
	float v = dot ( way, turned ) / facing;
	float away = dot ( up, turned ) / facing;

	if ( !( u >= 0.0f && v >= 0.0f && u + v <= 1.0f && away > hit.near && away < hit.away ) )
		return false;

	hit.away = away;
	hit.u = u;
	hit.v = v;

	return true;

}