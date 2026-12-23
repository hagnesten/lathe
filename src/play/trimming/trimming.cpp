#include "play/trimming/trimming.h"
#include "play/outlining/outlining.h"
#include "play/shadowing/shadowing.h"
#include "play/stenciling/stenciling.h"
#include "play/graining/graining.h"
#include "play/tiling/tiling.h"
#include "physics/geometry/outlines/outlines.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "sdk/lathe/lathe.h"

bool play::trimming_apart ( const stock::vector2* a, int32_t a_count, const stock::vector2* b, int32_t b_count ) {

	stock::vector2 low [ 2 ] = { a [ 0 ], b [ 0 ] };
	stock::vector2 high [ 2 ] = { a [ 0 ], b [ 0 ] };

	for ( int32_t i = 0; i < a_count + b_count; i++ ) {

		int32_t which = i < a_count ? 0 : 1;
		stock::vector2 at = which == 0 ? a [ i ] : b [ i - a_count ];

		low [ which ] = { stock::min ( low [ which ].x, at.x ), stock::min ( low [ which ].y, at.y ) };
		high [ which ] = { stock::max ( high [ which ].x, at.x ), stock::max ( high [ which ].y, at.y ) };

	}

	return low [ 0 ].x > high [ 1 ].x || low [ 1 ].x > high [ 0 ].x || low [ 0 ].y > high [ 1 ].y || low [ 1 ].y > high [ 0 ].y;

}

void play::trimming_picture ( const code::module_picture& picture, float left, float top, float right, float bottom, stock::list < float >& points, stock::list < int32_t >& counts ) {

	const float corners [ 4 ] [ 2 ] = { { left, top }, { right, top }, { right, bottom }, { left, bottom } };
	float c = stock::cos ( picture.angle );
	float s = stock::sin ( picture.angle );

	for ( const float* corner : corners ) {

		float x = ( corner [ 0 ] - 0.5f ) * picture.size [ 0 ] * ( picture.flip_x ? -1.0f : 1.0f );
		float y = ( corner [ 1 ] - 0.5f ) * picture.size [ 1 ] * ( picture.flip_y ? -1.0f : 1.0f );

		points.push ( picture.center [ 0 ] + x * c - y * s );
		points.push ( picture.center [ 1 ] + x * s + y * c );

	}

	counts.push ( 4 );

}

void play::trimming_grains ( const code::module_picture& picture, stock::list < float >& points, stock::list < int32_t >& counts ) {

	stock::list < uint8_t > free;
	stock::list < tiling_rect > rects;
	float across = static_cast < float > ( picture.width );
	float down = static_cast < float > ( picture.height );

	free.fill ( picture.width * picture.height, 0 );

	for ( int32_t i = 0; i < free.count ( ); i++ )
		free [ i ] = picture.pixels [ i * 4 + 3 ] >= TRIMMING_GRAIN_SOLID;

	tiling_cover ( free, picture.width, picture.height, true, rects );

	for ( const tiling_rect& rect : rects )
		trimming_picture ( picture, static_cast < float > ( rect.x ) / across, static_cast < float > ( rect.y ) / down, static_cast < float > ( rect.x + rect.width ) / across, static_cast < float > ( rect.y + rect.height ) / down, points, counts );

}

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

					if ( trimming_apart ( shape.data ( ), corners, by.corners.data ( ) + start, cutter ) )
						trimming_push ( next, shape );
					else
						trimming_shape ( shape, by.corners.data ( ) + start, cutter, nullptr, &next );

				}

				left = stock::move ( next );

			} else if ( !trimming_apart ( shape.data ( ), shape.count ( ), by.corners.data ( ) + start, cutter ) ) {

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

	tiling_map map;

	if ( tiling_read ( in, stencil, map ) ) {

		stock::list < tiling_solid > cells;

		tiling_drawn ( map, cells );
		shadowing_solids ( cells, item.placed, frame, points, counts );

	}

	if ( world::world_has ( in, stencil, in.types.grains_2d ) && graining_picture ( in, stencil, item.placed, frame, picture ) )
		trimming_grains ( picture, points, counts );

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

	if ( world::world_has ( in, stencil, in.types.sprite_2d ) && drawing_picture ( in, item, frame, picture ) )
		trimming_picture ( picture, 0.0f, 0.0f, 1.0f, 1.0f, points, counts );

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

void play::trimming_casters ( const world::world& in, world::entity one, const drawing_frame& frame, int32_t first_point, int32_t first_count, trimmed_memory& memory, stock::list < float >& points, stock::list < int32_t >& counts ) {

	stenciling_by cut = stenciling_of ( in, one );
	trimmed_shapes whole;
	trimmed_shapes left;

	if ( !cut.trims || !cut.stencil.valid ( ) || counts.count ( ) == first_count )
		return;

	if ( !memory.known || !( memory.stencil == cut.stencil ) ) {

		memory.known = true;
		memory.stencil = cut.stencil;
		memory.region = trimmed_shapes ( );
		memory.drawn = trimming_region ( in, cut.stencil, frame, 0, memory.region );

	}

	if ( !memory.drawn )
		return;

	for ( int32_t i = first_point; i + 1 < points.count ( ); i += 2 )
		whole.corners.push ( { points [ i ], points [ i + 1 ] } );

	for ( int32_t i = first_count; i < counts.count ( ); i++ )
		whole.counts.push ( counts [ i ] );

	trimming_run ( whole, memory.region, cut.outside, left );
	points.resize ( first_point );
	counts.resize ( first_count );

	for ( stock::vector2 corner : left.corners ) {

		points.push ( corner.x );
		points.push ( corner.y );

	}

	for ( int32_t i = 0; i < left.counts.count ( ) && counts.count ( ) < SHADOWING_CASTERS_MOST; i++ )
		counts.push ( left.counts [ i ] );

}