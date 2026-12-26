#include "play/shadowing/shadowing.h"
#include "play/bodies/bodies.h"
#include "play/casting/casting.h"
#include "play/framing/framing.h"
#include "play/outlining/outlining.h"
#include "play/tiling/tiling.h"
#include "play/trimming/trimming.h"
#include "world/queries/queries.h"
#include "world/types/types.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void play::shadowing_outlines ( world::world& in, const drawing_frame& frame, stock::list < float >& points, stock::list < int32_t >& counts, const shadowing_reach* reach ) {

	points.clear ( );
	counts.clear ( );

	world::query_walk maps;
	trimmed_memory memory;
	world::query_walk colliders;
	world::query_walk sprites;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.tile_map_2d, maps, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			int32_t first_point = points.count ( );
			int32_t first_count = counts.count ( );

			if ( !framing_shown ( in, chunk.ids [ r ], frame.sees ) || shadowing_source ( in, chunk.ids [ r ] ) == lathe::SHADOW_2D_NONE )
				continue;

			shadowing_tiles ( in, chunk.ids [ r ], drawing_place ( in, chunk.ids [ r ] ), frame, points, counts, reach );
			trimming_casters ( in, chunk.ids [ r ], frame, first_point, first_count, memory, points, counts );

		}

	}

	while ( world::query_each ( in, in.types.collider_2d, colliders, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count && counts.count ( ) < SHADOWING_CASTERS_MOST; r++ ) {

			if ( !framing_shown ( in, chunk.ids [ r ], frame.sees ) || shadowing_source ( in, chunk.ids [ r ] ) != lathe::SHADOW_2D_COLLIDER )
				continue;

			world::placed_transform placed = drawing_place ( in, chunk.ids [ r ] );
			stock::vector2 corners [ SHADOWING_ROUND_SIDES ];
			physics::shape form;
			int32_t first_point = points.count ( );
			int32_t first_count = counts.count ( );

			bodies_shape_2d ( world::world_read ( in, chunk.ids [ r ], in.types.collider_2d ), placed.scale, form );

			if ( form.sensor )
				continue;

			if ( outlining_used ( in, chunk.ids [ r ] ) )
				shadowing_drawn ( in, chunk.ids [ r ], placed, frame, points, counts );
			else
				shadowing_corners ( placed, frame, corners, shadowing_form ( form, corners ), points, counts );

			trimming_casters ( in, chunk.ids [ r ], frame, first_point, first_count, memory, points, counts );

		}

	}

	while ( world::query_each ( in, in.types.shadow_2d, sprites, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count && counts.count ( ) < SHADOWING_CASTERS_MOST; r++ ) {

			int32_t first_point = points.count ( );
			int32_t first_count = counts.count ( );

			if ( !framing_shown ( in, chunk.ids [ r ], frame.sees ) )
				continue;

			casting_shadow ( in, chunk.ids [ r ], drawing_place ( in, chunk.ids [ r ] ), frame, points, counts );
			trimming_casters ( in, chunk.ids [ r ], frame, first_point, first_count, memory, points, counts );

		}

	}

}

uint32_t play::shadowing_source ( const world::world& in, world::entity one ) {

	lathe::shadow_2d shadow;

	if ( !world::world_has ( in, one, in.types.shadow_2d ) )
		return lathe::SHADOW_2D_COLLIDER;

	stock::bytes_copy ( &shadow, world::world_read ( in, one, in.types.shadow_2d ), sizeof ( shadow ) );

	return shadow.from;

}

void play::shadowing_tiles ( const world::world& in, world::entity one, const world::placed_transform& placed, const drawing_frame& frame, stock::list < float >& points, stock::list < int32_t >& counts, const shadowing_reach* reach ) {

	stock::list < tiling_solid > solids;
	tiling_range within;
	tiling_map map;

	if ( !tiling_read ( in, one, map ) || !map.solid )
		return;

	tiling_solids ( map, solids, reach && shadowing_range ( map, placed, *reach, within ) ? &within : nullptr );
	shadowing_solids ( solids, placed, frame, points, counts );

}

bool play::shadowing_reached ( const stock::list < graphics::flat_light >& lamps, const drawing_frame& frame, shadowing_reach& out ) {

	bool any = false;

	if ( !( frame.scale > 0.0f ) )
		return false;

	for ( const graphics::flat_light& lamp : lamps ) {

		if ( !lamp.shadows )
			continue;

		if ( lamp.kind == graphics::flat_light_kind::SUN )
			return false;

		float far = lamp.radius + lamp.soft + lamp.half [ 0 ] + lamp.half [ 1 ];

		if ( lamp.center [ 0 ] + far < frame.left || lamp.center [ 0 ] - far > frame.left + frame.width || lamp.center [ 1 ] + far < frame.top || lamp.center [ 1 ] - far > frame.top + frame.height )
			continue;

		double x = frame.x + static_cast < double > ( ( lamp.center [ 0 ] - frame.left - frame.width * 0.5f ) / frame.scale );
		double y = frame.y - static_cast < double > ( ( lamp.center [ 1 ] - frame.top - frame.height * 0.5f ) / frame.scale );
		double wide = static_cast < double > ( far / frame.scale );

		out.low_x = any ? stock::min ( out.low_x, x - wide ) : x - wide;
		out.low_y = any ? stock::min ( out.low_y, y - wide ) : y - wide;
		out.high_x = any ? stock::max ( out.high_x, x + wide ) : x + wide;
		out.high_y = any ? stock::max ( out.high_y, y + wide ) : y + wide;
		any = true;

	}

	return any;

}

bool play::shadowing_range ( const tiling_map& map, const world::placed_transform& placed, const shadowing_reach& reach, tiling_range& out ) {

	double low_x = 0.0;
	double low_y = 0.0;
	double high_x = 0.0;
	double high_y = 0.0;

	if ( !( map.cell [ 0 ] > 0.0f ) || !( map.cell [ 1 ] > 0.0f ) )
		return false;

	for ( int32_t corner = 0; corner < 4; corner++ ) {

		double x = 0.0;
		double y = 0.0;

		if ( !tiling_unplace ( placed, ( corner & 1 ) ? reach.high_x : reach.low_x, ( corner & 2 ) ? reach.high_y : reach.low_y, x, y ) )
			return false;

		low_x = corner == 0 ? x : stock::min ( low_x, x );
		low_y = corner == 0 ? y : stock::min ( low_y, y );
		high_x = corner == 0 ? x : stock::max ( high_x, x );
		high_y = corner == 0 ? y : stock::max ( high_y, y );

	}

	out = tiling_visible ( map, low_x - map.cell [ 0 ], low_y - map.cell [ 1 ], high_x + map.cell [ 0 ], high_y + map.cell [ 1 ] );

	return true;

}

void play::shadowing_solids ( const stock::list < tiling_solid >& solids, const world::placed_transform& placed, const drawing_frame& frame, stock::list < float >& points, stock::list < int32_t >& counts ) {

	for ( int32_t i = 0; i < solids.count ( ) && counts.count ( ) < SHADOWING_CASTERS_MOST; i++ ) {

		const tiling_solid& solid = solids [ i ];

		for ( int32_t c = 0; c < solid.count; c++ ) {

			double x = 0.0;
			double y = 0.0;

			tiling_place ( placed, solid.x + solid.corners [ c ].x, solid.y + solid.corners [ c ].y, x, y );
			drawing_point ( frame, x, y, points );

		}

		counts.push ( solid.count );

	}

}

void play::shadowing_drawn ( const world::world& in, world::entity one, const world::placed_transform& placed, const drawing_frame& frame, stock::list < float >& points, stock::list < int32_t >& counts ) {

	stock::list < stock::vector2 > outline;
	stock::list < stock::vector2 > corners;
	stock::list < physics::outline_loop > loops;
	bool closed = true;

	if ( !outlining_points ( in, one, placed.scale, outline, closed ) )
		return;

	if ( closed )
		physics::outlines_split ( outline, loops );

	for ( const physics::outline_loop& loop : loops ) {

		corners.clear ( );

		for ( int32_t corner : loop.corners )
			corners.push ( outline [ corner ] );

		shadowing_corners ( placed, frame, corners.data ( ), corners.count ( ), points, counts );

	}

	for ( int32_t i = 0; !closed && i + 1 < outline.count ( ); i++ )
		shadowing_corners ( placed, frame, &outline [ i ], 2, points, counts );

}

void play::shadowing_corners ( const world::placed_transform& placed, const drawing_frame& frame, const stock::vector2* corners, int32_t count, stock::list < float >& points, stock::list < int32_t >& counts ) {

	float turn = drawing_turn ( placed.rotation );
	float c = stock::cos ( turn );
	float s = stock::sin ( turn );

	for ( int32_t i = 0; i < count; i++ )
		drawing_point ( frame, placed.position.x + corners [ i ].x * c - corners [ i ].y * s, placed.position.y + corners [ i ].x * s + corners [ i ].y * c, points );

	counts.push ( count );

}

int32_t play::shadowing_form ( const physics::shape& form, stock::vector2* out ) {

	const stock::vector2 middle = { form.offset.position.x, form.offset.position.y };

	if ( form.kind == physics::shape_kind::BOX ) {

		const stock::vector2 half = { form.half.x, form.half.y };

		out [ 0 ] = middle - half;
		out [ 1 ] = middle + stock::vector2 { half.x, -half.y };
		out [ 2 ] = middle + half;
		out [ 3 ] = middle + stock::vector2 { -half.x, half.y };

		return 4;

	}

	float straight = form.kind == physics::shape_kind::CAPSULE ? form.half_height : 0.0f;

	for ( int32_t i = 0; i < SHADOWING_ROUND_SIDES; i++ ) {

		float angle = 2.0f * stock::pi_float * ( static_cast < float > ( i ) + 0.5f ) / static_cast < float > ( SHADOWING_ROUND_SIDES );

		out [ i ] = middle + stock::vector2 { form.radius * stock::cos ( angle ), form.radius * stock::sin ( angle ) + ( i < SHADOWING_ROUND_SIDES / 2 ? straight : -straight ) };

	}

	return SHADOWING_ROUND_SIDES;

}