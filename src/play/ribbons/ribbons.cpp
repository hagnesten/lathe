#include "play/ribbons/ribbons.h"
#include "physics/geometry/outlines/outlines.h"
#include "play/outlining/outlining.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

bool play::ribbons_meshes ( const world::world& in, const drawing_item& item, const drawing_frame& view, ribbon_mesh& fill, ribbon_mesh& edge ) {

	lathe::ribbon_2d look;
	stock::list < stock::vector2 > line;
	stock::list < ribbon_corner > made;
	bool closed = false;

	fill.shown = code::module_mesh ( );
	edge.shown = code::module_mesh ( );

	if ( !world::cells_read ( in, item.one, in.types.ribbon_2d, look ) || !outlining_points ( in, item.one, item.placed.scale, line, closed ) )
		return false;

	if ( closed && look.fill.slot != 0 ) {

		ribbons_fill ( line, look.tile, ribbons_seen ( item.placed, view ), made );
		ribbons_screen ( made, item.placed, view, fill );
		fill.shown.path = world::cells_text ( in, look.fill );

	}

	made.clear ( );
	ribbons_edge ( line, closed, look, made );
	ribbons_screen ( made, item.placed, view, edge );
	edge.shown.path = world::cells_text ( in, look.edge );

	ribbon_mesh* both [ 2 ] = { &fill, &edge };

	for ( ribbon_mesh* one : both ) {

		stock::bytes_copy ( one->shown.color, &look.color, 16 );
		one->shown.crisp = !look.smooth;

		if ( !one->shown.path || !one->shown.path [ 0 ] )
			one->shown.count = 0;

	}

	return fill.shown.count >= 3 || edge.shown.count >= 3;

}

void play::ribbons_edge ( const stock::list < stock::vector2 >& line, bool closed, const lathe::ribbon_2d& look, stock::list < ribbon_corner >& out ) {

	int32_t count = line.count ( );
	int32_t sides = closed ? count : count - 1;
	float width = look.width;
	float whole = 0.0f;
	float length = stock::max ( look.length, RIBBONS_LEAST );

	if ( !( width > 0.0f ) || count < 2 )
		return;

	for ( int32_t i = 0; i < sides; i++ )
		whole += stock::length ( line [ ( i + 1 ) % count ] - line [ i ] );

	if ( !( whole > 0.0f ) )
		return;

	float repeats = whole / length;

	if ( closed || look.fits )
		length = whole / stock::max ( stock::round ( repeats ), 1.0f );

	float gone = 0.0f;

	for ( int32_t i = 0; i < sides; i++ ) {

		stock::vector2 from = line [ i ];
		stock::vector2 to = line [ ( i + 1 ) % count ];
		stock::vector2 from_side = ribbons_side ( line, closed, i ) * width;
		stock::vector2 to_side = ribbons_side ( line, closed, ( i + 1 ) % count ) * width;
		float reach = stock::length ( to - from );
		float at = 0.0f;

		while ( at < reach - RIBBONS_LEAST * 0.01f && out.count ( ) < RIBBONS_PIECES_MOST * 6 ) {

			float start = ( gone + at ) / length;

			start -= stock::floor ( start + 1.0e-4f );

			float step = stock::min ( ( 1.0f - start ) * length, reach - at );
			float low = at / reach;
			float high = ( at + step ) / reach;
			stock::vector2 a = from + ( to - from ) * low;
			stock::vector2 b = from + ( to - from ) * high;
			stock::vector2 a_side = from_side + ( to_side - from_side ) * low;
			stock::vector2 b_side = from_side + ( to_side - from_side ) * high;

			ribbons_quad ( a - a_side * ( 1.0f - look.outside ), a_side, b - b_side * ( 1.0f - look.outside ), b_side, stock::max ( start, 0.0f ), stock::min ( start + step / length, 1.0f ), out );
			at += step;

		}

		gone += reach;

	}

}

stock::vector2 play::ribbons_side ( const stock::list < stock::vector2 >& line, bool closed, int32_t index ) {

	int32_t count = line.count ( );
	bool first = !closed && index == 0;
	bool last = !closed && index == count - 1;
	float way = closed ? -1.0f : 1.0f;
	stock::vector2 before = stock::normalize ( line [ index ] - line [ ( index + count - 1 ) % count ] );
	stock::vector2 after = stock::normalize ( line [ ( index + 1 ) % count ] - line [ index ] );

	if ( first )
		before = after;

	if ( last )
		after = before;

	stock::vector2 one = { -before.y * way, before.x * way };
	stock::vector2 two = { -after.y * way, after.x * way };
	stock::vector2 middle = stock::normalize ( one + two );
	float shrink = middle.x * one.x + middle.y * one.y;

	if ( !( shrink > 0.0f ) )
		return one;

	return middle * stock::min ( 1.0f / shrink, RIBBONS_MITER );

}

void play::ribbons_quad ( stock::vector2 from, stock::vector2 from_side, stock::vector2 to, stock::vector2 to_side, float start, float end, stock::list < ribbon_corner >& out ) {

	const ribbon_corner corners [ 4 ] = { { from, { start, 1.0f } }, { to, { end, 1.0f } }, { to + to_side, { end, 0.0f } }, { from + from_side, { start, 0.0f } } };

	const int32_t order [ 6 ] = { 0, 1, 2, 0, 2, 3 };

	for ( int32_t i : order )
		out.push ( corners [ i ] );

}

void play::ribbons_fill ( const stock::list < stock::vector2 >& line, float tile, const ribbon_window& seen, stock::list < ribbon_corner >& out ) {

	stock::list < physics::outline_loop > loops;
	int32_t cells = 0;

	physics::outlines_split ( line, loops );

	for ( const physics::outline_loop& loop : loops ) {

		ribbon_corner whole [ RIBBONS_CORNERS_MOST ];
		ribbon_window box;
		int32_t count = stock::min ( loop.corners.count ( ), RIBBONS_CORNERS_MOST - 4 );

		if ( count < 3 )
			continue;

		box.low = line [ loop.corners [ 0 ] ];
		box.high = box.low;

		for ( int32_t i = 0; i < count; i++ ) {

			stock::vector2 at = line [ loop.corners [ i ] ];

			whole [ i ].at = at;
			box.low = { stock::min ( box.low.x, at.x ), stock::min ( box.low.y, at.y ) };
			box.high = { stock::max ( box.high.x, at.x ), stock::max ( box.high.y, at.y ) };

		}

		box.low = { stock::max ( box.low.x, seen.low.x ), stock::max ( box.low.y, seen.low.y ) };
		box.high = { stock::min ( box.high.x, seen.high.x ), stock::min ( box.high.y, seen.high.y ) };

		if ( !( box.high.x > box.low.x ) || !( box.high.y > box.low.y ) )
			continue;

		float side = stock::max ( tile, stock::max ( RIBBONS_LEAST, stock::max ( box.high.x - box.low.x, box.high.y - box.low.y ) / 128.0f ) );
		int32_t left = static_cast < int32_t > ( stock::floor ( box.low.x / side ) );
		int32_t right = static_cast < int32_t > ( stock::floor ( box.high.x / side ) );
		int32_t bottom = static_cast < int32_t > ( stock::floor ( box.low.y / side ) );
		int32_t top = static_cast < int32_t > ( stock::floor ( box.high.y / side ) );

		for ( int32_t y = bottom; y <= top; y++ ) {

			for ( int32_t x = left; x <= right && cells < RIBBONS_CELLS_MOST; x++ ) {

				ribbon_corner one [ RIBBONS_CORNERS_MOST ];
				ribbon_corner two [ RIBBONS_CORNERS_MOST ];
				float low_x = static_cast < float > ( x ) * side;
				float low_y = static_cast < float > ( y ) * side;
				int32_t kept = ribbons_clip ( whole, count, 0, low_x, true, one );

				kept = ribbons_clip ( one, kept, 0, low_x + side, false, two );
				kept = ribbons_clip ( two, kept, 1, low_y, true, one );
				kept = ribbons_clip ( one, kept, 1, low_y + side, false, two );
				cells++;

				for ( int32_t i = 0; i < kept; i++ )
					two [ i ].look = { stock::clamp ( ( two [ i ].at.x - low_x ) / side, 0.0f, 1.0f ), stock::clamp ( 1.0f - ( two [ i ].at.y - low_y ) / side, 0.0f, 1.0f ) };

				for ( int32_t i = 2; i < kept; i++ ) {

					out.push ( two [ 0 ] );
					out.push ( two [ i - 1 ] );
					out.push ( two [ i ] );

				}

			}

		}

	}

}

int32_t play::ribbons_clip ( const ribbon_corner* from, int32_t count, int32_t axis, float limit, bool above, ribbon_corner* out ) {

	int32_t made = 0;

	auto depth = [ & ] ( stock::vector2 at ) {

		float value = axis == 0 ? at.x : at.y;

		return above ? value - limit : limit - value;

	};

	for ( int32_t i = 0; i < count && made < RIBBONS_CORNERS_MOST - 1; i++ ) {

		stock::vector2 a = from [ i ].at;
		stock::vector2 b = from [ ( i + 1 ) % count ].at;
		float in = depth ( a );
		float next = depth ( b );

		if ( in >= 0.0f )
			out [ made++ ].at = a;

		if ( ( in > 0.0f && next < 0.0f ) || ( in < 0.0f && next > 0.0f ) )
			out [ made++ ].at = a + ( b - a ) * ( in / ( in - next ) );

	}

	return made < 3 ? 0 : made;

}

void play::ribbons_screen ( const stock::list < ribbon_corner >& from, const world::placed_transform& placed, const drawing_frame& view, ribbon_mesh& out ) {

	float turn = drawing_turn ( placed.rotation );
	float c = stock::cos ( turn );
	float s = stock::sin ( turn );

	out.points.clear ( );
	out.corners.clear ( );

	for ( const ribbon_corner& one : from ) {

		float x = one.at.x * c - one.at.y * s;
		float y = one.at.x * s + one.at.y * c;

		out.points.push ( view.left + view.width * 0.5f + ( static_cast < float > ( placed.position.x - view.x ) + x ) * view.scale );
		out.points.push ( view.top + view.height * 0.5f - ( static_cast < float > ( placed.position.y - view.y ) + y ) * view.scale );
		out.corners.push ( one.look.x );
		out.corners.push ( one.look.y );

	}

	out.shown.points = out.points.data ( );
	out.shown.corners = out.corners.data ( );
	out.shown.count = from.count ( );

}

play::ribbon_window play::ribbons_seen ( const world::placed_transform& placed, const drawing_frame& view ) {

	float turn = drawing_turn ( placed.rotation );
	float c = stock::cos ( turn );
	float s = stock::sin ( turn );
	float x = static_cast < float > ( view.x - placed.position.x );
	float y = static_cast < float > ( view.y - placed.position.y );
	float reach = 0.5f * stock::length ( stock::vector2 { view.width, view.height } ) / stock::max ( view.scale, 1.0e-6f );
	stock::vector2 middle = { x * c + y * s, y * c - x * s };

	return { { middle.x - reach, middle.y - reach }, { middle.x + reach, middle.y + reach } };

}