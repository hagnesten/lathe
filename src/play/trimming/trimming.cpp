#include "play/trimming/trimming.h"
#include "play/outlining/outlining.h"
#include "play/shadowing/shadowing.h"
#include "play/stenciling/stenciling.h"
#include "physics/geometry/outlines/outlines.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "sdk/lathe/lathe.h"

void play::trimming_push ( trimmed_shapes& into, const stock::list < stock::vector2 >& shape ) {

	if ( shape.count ( ) < 2 )
		return;

	for ( stock::vector2 corner : shape )
		into.corners.push ( corner );

	into.counts.push ( shape.count ( ) );

}

void play::trimming_half ( const stock::list < stock::vector2 >& shape, stock::vector2 a, stock::vector2 b, bool inside, stock::list < stock::vector2 >& out ) {

	int32_t count = shape.count ( );
	int32_t sides = count == 2 ? 1 : count;
	float turned = inside ? 1.0f : -1.0f;

	auto side = [ & ] ( stock::vector2 point ) {

		return ( ( b.x - a.x ) * ( point.y - a.y ) - ( b.y - a.y ) * ( point.x - a.x ) ) * turned;

	};

	out.clear ( );

	for ( int32_t i = 0; i < sides; i++ ) {

		stock::vector2 from = shape [ i ];
		stock::vector2 to = shape [ ( i + 1 ) % count ];
		float here = side ( from );
		float there = side ( to );

		if ( here >= 0.0f )
			out.push ( from );

		if ( ( here > 0.0f && there < 0.0f ) || ( here < 0.0f && there > 0.0f ) )
			out.push ( from + ( to - from ) * ( here / ( here - there ) ) );

	}

	if ( count == 2 && side ( shape [ 1 ] ) >= 0.0f )
		out.push ( shape [ 1 ] );

	if ( out.count ( ) < stock::min ( count, 3 ) )
		out.clear ( );

}

void play::trimming_shape ( const stock::list < stock::vector2 >& shape, const stock::vector2* by, int32_t count, trimmed_shapes* inside, trimmed_shapes* outside ) {

	stock::list < stock::vector2 > left = shape;
	stock::list < stock::vector2 > part;
	float area = 0.0f;

	for ( int32_t i = 0; i < count; i++ )
		area += by [ i ].x * by [ ( i + 1 ) % count ].y - by [ i ].y * by [ ( i + 1 ) % count ].x;

	for ( int32_t i = 0; i < count && left.count ( ) >= 2; i++ ) {

		stock::vector2 a = by [ area > 0.0f ? i : count - 1 - i ];
		stock::vector2 b = by [ area > 0.0f ? ( i + 1 ) % count : ( count * 2 - 2 - i ) % count ];

		if ( outside ) {

			trimming_half ( left, a, b, false, part );
			trimming_push ( *outside, part );

		}

		trimming_half ( left, a, b, true, part );
		left = part;

	}

	if ( inside )
		trimming_push ( *inside, left );

}

void play::trimming_run ( const trimmed_shapes& from, const trimmed_shapes& by, bool outside, trimmed_shapes& out ) {

	int32_t first = 0;

	for ( int32_t count : from.counts ) {

		trimmed_shapes left;
		stock::list < stock::vector2 > shape;
		int32_t start = 0;

		for ( int32_t i = 0; i < count; i++ )
			shape.push ( from.corners [ first + i ] );

		first += count;

		if ( outside )
			trimming_push ( left, shape );

		for ( int32_t cutter : by.counts ) {

			if ( outside ) {

				trimmed_shapes next;
				int32_t at = 0;

				for ( int32_t corners : left.counts ) {

					shape.clear ( );

					for ( int32_t i = 0; i < corners; i++ )
						shape.push ( left.corners [ at + i ] );

					at += corners;
					trimming_shape ( shape, by.corners.data ( ) + start, cutter, nullptr, &next );

				}

				left = next;

			} else {

				trimming_shape ( shape, by.corners.data ( ) + start, cutter, &left, nullptr );

			}

			start += cutter;

		}

		for ( stock::vector2 corner : left.corners )
			out.corners.push ( corner );

		for ( int32_t corners : left.counts )
			out.counts.push ( corners );

	}

}

bool play::trimming_drawn ( const world::world& in, world::entity stencil, const drawing_frame& frame, trimmed_shapes& out ) {

	drawing_item item = drawing_item_of ( in, stencil );
	stock::list < float > points;
	stock::list < int32_t > counts;
	lathe::shape_2d look;
	code::module_picture picture;

	if ( world::world_has ( in, stencil, in.types.tile_map_2d ) || world::world_has ( in, stencil, in.types.grains_2d ) )
		return false;

	if ( world::cells_read ( in, stencil, in.types.shape_2d, look ) ) {

		stock::vector2 corners [ SHADOWING_ROUND_SIDES ] = { { -0.5f, -0.5f }, { 0.5f, -0.5f }, { 0.5f, 0.5f }, { -0.5f, 0.5f } };
		int32_t sides = look.kind == lathe::SHAPE_2D_CIRCLE ? SHADOWING_ROUND_SIDES : 4;

		for ( int32_t i = 0; sides == SHADOWING_ROUND_SIDES && i < sides; i++ ) {

			float angle = 2.0f * stock::pi_float * static_cast < float > ( i ) / static_cast < float > ( sides );

			corners [ i ] = { stock::cos ( angle ) * 0.5f, stock::sin ( angle ) * 0.5f };

		}

		for ( int32_t i = 0; i < sides; i++ )
			corners [ i ] = { corners [ i ].x * item.placed.scale.x, corners [ i ].y * item.placed.scale.y };

		shadowing_corners ( item.placed, frame, corners, sides, points, counts );

	}

	if ( world::world_has ( in, stencil, in.types.sprite_2d ) && drawing_picture ( in, item, frame, picture ) ) {

		const float corners [ 4 ] [ 2 ] = { { -0.5f, -0.5f }, { 0.5f, -0.5f }, { 0.5f, 0.5f }, { -0.5f, 0.5f } };
		float c = stock::cos ( picture.angle );
		float s = stock::sin ( picture.angle );

		for ( const float* corner : corners ) {

			float x = corner [ 0 ] * picture.size [ 0 ];
			float y = corner [ 1 ] * picture.size [ 1 ];

			points.push ( picture.center [ 0 ] + x * c - y * s );
			points.push ( picture.center [ 1 ] + x * s + y * c );

		}

		counts.push ( 4 );

	}

	if ( world::world_has ( in, stencil, in.types.ribbon_2d ) )
		shadowing_drawn ( in, stencil, item.placed, frame, points, counts );

	int32_t first = 0;

	for ( int32_t count : counts ) {

		for ( int32_t i = first; count >= 3 && i < first + count; i++ )
			out.corners.push ( { points [ i * 2 ], points [ i * 2 + 1 ] } );

		if ( count >= 3 )
			out.counts.push ( count );

		first += count;

	}

	return !out.counts.empty ( );

}

bool play::trimming_region ( const world::world& in, world::entity stencil, const drawing_frame& frame, int32_t depth, trimmed_shapes& out ) {

	stenciling_by cut = stenciling_of ( in, stencil );
	trimmed_shapes own;
	trimmed_shapes over;

	if ( depth >= TRIMMING_DEEPEST || !stenciling_cuts ( in, stencil ) || !trimming_drawn ( in, stencil, frame, own ) )
		return false;

	if ( cut.stencil.valid ( ) && trimming_region ( in, cut.stencil, frame, depth + 1, over ) )
		trimming_run ( own, over, cut.outside, out );
	else
		out = own;

	return true;

}

bool play::trimming_holds ( const trimmed_shapes& shapes, stock::vector2 point ) {

	int32_t first = 0;

	for ( int32_t count : shapes.counts ) {

		bool above = true;
		bool below = true;

		for ( int32_t i = 0; i < count; i++ ) {

			stock::vector2 a = shapes.corners [ first + i ];
			stock::vector2 b = shapes.corners [ first + ( i + 1 ) % count ];
			float side = ( b.x - a.x ) * ( point.y - a.y ) - ( b.y - a.y ) * ( point.x - a.x );

			above = above && side >= 0.0f;
			below = below && side <= 0.0f;

		}

		if ( count >= 3 && ( above || below ) )
			return true;

		first += count;

	}

	return false;

}

bool play::trimming_shows ( const world::world& in, world::entity one, const drawing_frame& frame, stock::vector2 point ) {

	stenciling_by cut = stenciling_of ( in, one );
	trimmed_shapes region;

	return !cut.stencil.valid ( ) || !trimming_region ( in, cut.stencil, frame, 0, region ) || trimming_holds ( region, point ) != cut.outside;

}

void play::trimming_casters ( const world::world& in, world::entity one, const drawing_frame& frame, int32_t first_point, int32_t first_count, stock::list < float >& points, stock::list < int32_t >& counts ) {

	stenciling_by cut = stenciling_of ( in, one );
	trimmed_shapes whole;
	trimmed_shapes region;
	trimmed_shapes left;

	if ( !cut.trims || !cut.stencil.valid ( ) || counts.count ( ) == first_count || !trimming_region ( in, cut.stencil, frame, 0, region ) )
		return;

	for ( int32_t i = first_point; i + 1 < points.count ( ); i += 2 )
		whole.corners.push ( { points [ i ], points [ i + 1 ] } );

	for ( int32_t i = first_count; i < counts.count ( ); i++ )
		whole.counts.push ( counts [ i ] );

	trimming_run ( whole, region, cut.outside, left );
	points.resize ( first_point );
	counts.resize ( first_count );

	for ( stock::vector2 corner : left.corners ) {

		points.push ( corner.x );
		points.push ( corner.y );

	}

	for ( int32_t i = 0; i < left.counts.count ( ) && counts.count ( ) < SHADOWING_CASTERS_MOST; i++ )
		counts.push ( left.counts [ i ] );

}