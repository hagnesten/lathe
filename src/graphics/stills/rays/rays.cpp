#include "graphics/stills/rays/rays.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void graphics::ray_box::hold ( stock::vector3 point ) {

	low = { stock::min ( low.x, point.x ), stock::min ( low.y, point.y ), stock::min ( low.z, point.z ) };
	high = { stock::max ( high.x, point.x ), stock::max ( high.y, point.y ), stock::max ( high.z, point.z ) };

}

void graphics::ray_box::hold ( const ray_box& other ) {

	low = { stock::min ( low.x, other.low.x ), stock::min ( low.y, other.low.y ), stock::min ( low.z, other.low.z ) };
	high = { stock::max ( high.x, other.high.x ), stock::max ( high.y, other.high.y ), stock::max ( high.z, other.high.z ) };

}

float graphics::ray_box::area ( ) const {

	stock::vector3 size = high - low;

	return size.x < 0.0f ? 0.0f : size.x * size.y + size.y * size.z + size.z * size.x;

}

float graphics::rays_axis ( stock::vector3 of, int32_t axis ) {

	return axis == 0 ? of.x : axis == 1 ? of.y : of.z;

}

int32_t graphics::rays_bin ( const ray_cut& cut, stock::vector3 middle ) {

	return stock::clamp ( static_cast < int32_t > ( ( rays_axis ( middle, cut.axis ) - cut.low ) / cut.wide * RAYS_BINS ), 0, RAYS_BINS - 1 );

}

graphics::ray_cut graphics::rays_cut ( const stock::list < ray_box >& boxes, const stock::list < int32_t >& order, const ray_part& part ) {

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

int32_t graphics::rays_split ( const stock::list < ray_box >& boxes, stock::list < int32_t >& order, const ray_part& part ) {

	ray_cut cut = part.depth < RAYS_EVEN_DEPTH ? rays_cut ( boxes, order, part ) : ray_cut ( );
	int32_t left = part.first;

	if ( cut.axis < 0 )
		return part.count / 2;

	for ( int32_t i = part.first; i < part.first + part.count; i++ ) {

		const ray_box& box = boxes [ order [ i ] ];

		if ( rays_bin ( cut, ( box.low + box.high ) * 0.5f ) < cut.bin )
			stock::swap ( order [ i ], order [ left++ ] );

	}

	return left - part.first;

}

void graphics::rays_build ( const stock::list < stock::vector3 >& points, const stock::list < ray_triangle >& triangles, ray_tree& out ) {

	stock::list < ray_box > boxes;
	stock::list < ray_part > waiting;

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

bool graphics::rays_box ( const ray_box& box, stock::vector3 from, stock::vector3 inverse, float reach, float& near ) {

	float enters = 0.0f;
	float leaves = reach;

	for ( int32_t axis = 0; axis < 3; axis++ ) {

		float start = rays_axis ( from, axis );
		float slope = rays_axis ( inverse, axis );
		float a = ( rays_axis ( box.low, axis ) - start ) * slope;
		float b = ( rays_axis ( box.high, axis ) - start ) * slope;

		if ( a > b )
			stock::swap ( a, b );

		enters = a > enters ? a : enters;
		leaves = b < leaves ? b : leaves;

	}

	near = enters;

	return enters <= leaves * 1.000001f;

}

bool graphics::rays_touch ( const stock::list < stock::vector3 >& points, const ray_triangle& one, stock::vector3 from, stock::vector3 way, ray_hit& hit ) {

	stock::vector3 corner = points [ one.corners [ 0 ] ];
	stock::vector3 across = points [ one.corners [ 1 ] ] - corner;
	stock::vector3 up = points [ one.corners [ 2 ] ] - corner;
	stock::vector3 side = stock::cross ( way, up );
	float facing = stock::dot ( across, side );

	if ( facing == 0.0f )
		return false;

	stock::vector3 gap = from - corner;
	stock::vector3 turned = stock::cross ( gap, across );
	float u = stock::dot ( gap, side ) / facing;
	float v = stock::dot ( way, turned ) / facing;
	float away = stock::dot ( up, turned ) / facing;

	if ( !( u >= 0.0f && v >= 0.0f && u + v <= 1.0f && away > 0.0f && away < hit.away ) )
		return false;

	hit.away = away;
	hit.u = u;
	hit.v = v;

	return true;

}