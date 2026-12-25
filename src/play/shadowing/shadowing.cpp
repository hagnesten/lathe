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

void play::shadowing_outlines ( world::world& in, const drawing_frame& frame, stock::list < float >& points, stock::list < int32_t >& counts ) {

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

			shadowing_tiles ( in, chunk.ids [ r ], drawing_place ( in, chunk.ids [ r ] ), frame, points, counts );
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

void play::shadowing_tiles ( const world::world& in, world::entity one, const world::placed_transform& placed, const drawing_frame& frame, stock::list < float >& points, stock::list < int32_t >& counts ) {

	stock::list < tiling_solid > solids;
	tiling_map map;

	if ( !tiling_read ( in, one, map ) || !map.solid )
		return;

	tiling_solids ( map, solids );
	shadowing_solids ( solids, placed, frame, points, counts );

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