#include "films/hevc/smoothing/smoothing.h"
#include "films/hevc/beside/beside.h"
#include "films/hevc/tables/limits/limits.h"
#include "films/hevc/tables/modes/modes.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

bool films::hevc_move_apart ( const hevc_move& one, const hevc_move& other ) {

	return stock::abs ( one.x - other.x ) >= 4 || stock::abs ( one.y - other.y ) >= 4;

}

bool films::hevc_motion_apart ( const hevc_decoder& of, int32_t one, int32_t other, const hevc_slice& first, const hevc_slice& second ) {

	const hevc_motion& a = of.pictures [ of.current ].motions [ one ];
	const hevc_motion& b = of.pictures [ of.current ].motions [ other ];
	int32_t mine [ 2 ] = { -1, -1 };
	int32_t theirs [ 2 ] = { -1, -1 };

	for ( int32_t list = 0; list < 2; list++ ) {

		if ( a.refs [ list ] >= 0 )
			mine [ list ] = first.pictures [ list ] [ a.refs [ list ] ];

		if ( b.refs [ list ] >= 0 )
			theirs [ list ] = second.pictures [ list ] [ b.refs [ list ] ];

	}

	bool straight = mine [ 0 ] == theirs [ 0 ] && mine [ 1 ] == theirs [ 1 ];
	bool crossed = mine [ 0 ] == theirs [ 1 ] && mine [ 1 ] == theirs [ 0 ];

	if ( !straight && !crossed )
		return true;

	bool far_straight = false;
	bool far_crossed = false;

	for ( int32_t list = 0; list < 2; list++ ) {

		if ( mine [ list ] < 0 )
			continue;

		far_straight = far_straight || hevc_move_apart ( a.moves [ list ], b.moves [ list ] );
		far_crossed = far_crossed || hevc_move_apart ( a.moves [ list ], b.moves [ 1 - list ] );

	}

	return ( !straight || far_straight ) && ( !crossed || far_crossed );

}

films::hevc_edge films::hevc_edge_at ( const hevc_decoder& of, int32_t x, int32_t y, bool lying ) {

	const hevc_spot& after = hevc_spot_at ( of, x, y );
	int32_t turn = after.edges & ( lying ? HEVC_EDGE_TOP_TURN : HEVC_EDGE_LEFT_TURN );
	int32_t move = after.edges & ( lying ? HEVC_EDGE_TOP_MOVE : HEVC_EDGE_LEFT_MOVE );
	hevc_edge made;

	if ( ( turn | move ) == 0 )
		return made;

	int32_t to_x = lying ? x : x - 1;
	int32_t to_y = lying ? y - 1 : y;
	int32_t mine = hevc_tree_at ( of, x, y );
	int32_t theirs = hevc_tree_at ( of, to_x, to_y );
	const hevc_tree& tree = of.trees [ mine ];
	const hevc_tree& other = of.trees [ theirs ];

	if ( tree.slice < 0 || other.slice < 0 )
		return made;

	const hevc_slice& slice = *of.slices [ tree.slice ];

	if ( slice.head.smooth_off )
		return made;

	if ( tree.address != other.address && !slice.head.across )
		return made;

	if ( of.tiles [ mine ] != of.tiles [ theirs ] && !of.look.across_tiles )
		return made;

	const hevc_spot& before = hevc_spot_at ( of, to_x, to_y );

	if ( ( ( after.marks | before.marks ) & HEVC_SPOT_INSIDE ) != 0 )
		made.strength = 2;
	else if ( turn != 0 && ( ( after.marks | before.marks ) & HEVC_SPOT_CODED ) != 0 )
		made.strength = 1;
	else if ( hevc_motion_apart ( of, ( y >> 2 ) * of.across + ( x >> 2 ), ( to_y >> 2 ) * of.across + ( to_x >> 2 ), slice, *of.slices [ other.slice ] ) )
		made.strength = 1;

	made.quant = ( after.quant + before.quant + 1 ) >> 1;
	made.raise_b = slice.head.smooth_b;
	made.raise_t = slice.head.smooth_t;
	made.keep_before = ( before.marks & HEVC_SPOT_EXACT ) != 0;
	made.keep_after = ( after.marks & HEVC_SPOT_EXACT ) != 0;

	return made;

}

void films::hevc_line_strong ( uint16_t* at, int32_t step, int32_t limit, const hevc_edge& edge ) {

	int32_t p0 = at [ -step ];
	int32_t p1 = at [ -step * 2 ];
	int32_t p2 = at [ -step * 3 ];
	int32_t p3 = at [ -step * 4 ];
	int32_t q0 = at [ 0 ];
	int32_t q1 = at [ step ];
	int32_t q2 = at [ step * 2 ];
	int32_t q3 = at [ step * 3 ];
	int32_t most = limit * 2;

	if ( !edge.keep_before ) {

		at [ -step ] = static_cast < uint16_t > ( stock::clamp ( ( p2 + 2 * p1 + 2 * p0 + 2 * q0 + q1 + 4 ) >> 3, p0 - most, p0 + most ) );
		at [ -step * 2 ] = static_cast < uint16_t > ( stock::clamp ( ( p2 + p1 + p0 + q0 + 2 ) >> 2, p1 - most, p1 + most ) );
		at [ -step * 3 ] = static_cast < uint16_t > ( stock::clamp ( ( 2 * p3 + 3 * p2 + p1 + p0 + q0 + 4 ) >> 3, p2 - most, p2 + most ) );

	}

	if ( !edge.keep_after ) {

		at [ 0 ] = static_cast < uint16_t > ( stock::clamp ( ( p1 + 2 * p0 + 2 * q0 + 2 * q1 + q2 + 4 ) >> 3, q0 - most, q0 + most ) );
		at [ step ] = static_cast < uint16_t > ( stock::clamp ( ( p0 + q0 + q1 + q2 + 2 ) >> 2, q1 - most, q1 + most ) );
		at [ step * 2 ] = static_cast < uint16_t > ( stock::clamp ( ( p0 + q0 + q1 + 3 * q2 + 2 * q3 + 4 ) >> 3, q2 - most, q2 + most ) );

	}

}

void films::hevc_line_weak ( uint16_t* at, int32_t step, int32_t limit, bool more_before, bool more_after, int32_t most, const hevc_edge& edge ) {

	int32_t p0 = at [ -step ];
	int32_t p1 = at [ -step * 2 ];
	int32_t p2 = at [ -step * 3 ];
	int32_t q0 = at [ 0 ];
	int32_t q1 = at [ step ];
	int32_t q2 = at [ step * 2 ];
	int32_t change = ( 9 * ( q0 - p0 ) - 3 * ( q1 - p1 ) + 8 ) >> 4;

	if ( stock::abs ( change ) >= limit * 10 )
		return;

	change = stock::clamp ( change, -limit, limit );

	if ( !edge.keep_before ) {

		at [ -step ] = static_cast < uint16_t > ( stock::clamp ( p0 + change, 0, most ) );

		if ( more_before )
			at [ -step * 2 ] = static_cast < uint16_t > ( stock::clamp ( p1 + stock::clamp ( ( ( ( p2 + p0 + 1 ) >> 1 ) - p1 + change ) >> 1, -( limit >> 1 ), limit >> 1 ), 0, most ) );

	}

	if ( !edge.keep_after ) {

		at [ 0 ] = static_cast < uint16_t > ( stock::clamp ( q0 - change, 0, most ) );

		if ( more_after )
			at [ step ] = static_cast < uint16_t > ( stock::clamp ( q1 + stock::clamp ( ( ( ( q2 + q0 + 1 ) >> 1 ) - q1 - change ) >> 1, -( limit >> 1 ), limit >> 1 ), 0, most ) );

	}

}

void films::hevc_smooth_luma ( hevc_decoder& of, int32_t x, int32_t y, bool lying, const hevc_edge& edge ) {

	int32_t stride = of.strides [ 0 ];
	int32_t step = lying ? stride : 1;
	int32_t along = lying ? 1 : stride;
	uint16_t* first = of.pictures [ of.current ].planes [ 0 ].data ( ) + static_cast < int64_t > ( y ) * stride + x;
	uint16_t* last = first + along * 3;
	int32_t up = 1 << ( of.now.depth - 8 );
	int32_t flat = hevc_limits_b [ stock::clamp ( edge.quant + edge.raise_b, 0, HEVC_LIMITS_B - 1 ) ] * up;
	int32_t limit = hevc_limits_t [ stock::clamp ( edge.quant + 2 * ( edge.strength - 1 ) + edge.raise_t, 0, HEVC_LIMITS_T - 1 ) ] * up;
	int32_t before [ 2 ] = { };
	int32_t after [ 2 ] = { };
	bool strong = true;

	for ( int32_t i = 0; i < 2; i++ ) {

		const uint16_t* at = i == 0 ? first : last;

		before [ i ] = stock::abs ( at [ -step * 3 ] - 2 * at [ -step * 2 ] + at [ -step ] );
		after [ i ] = stock::abs ( at [ step * 2 ] - 2 * at [ step ] + at [ 0 ] );

	}

	if ( before [ 0 ] + before [ 1 ] + after [ 0 ] + after [ 1 ] >= flat )
		return;

	for ( int32_t i = 0; i < 2; i++ ) {

		const uint16_t* at = i == 0 ? first : last;

		strong = strong && 2 * ( before [ i ] + after [ i ] ) < flat >> 2;
		strong = strong && stock::abs ( at [ -step * 4 ] - at [ -step ] ) + stock::abs ( at [ 0 ] - at [ step * 3 ] ) < flat >> 3;
		strong = strong && stock::abs ( at [ -step ] - at [ 0 ] ) < ( 5 * limit + 1 ) >> 1;

	}

	int32_t side = ( flat + ( flat >> 1 ) ) >> 3;

	for ( int32_t i = 0; i < 4; i++ ) {

		if ( strong )
			hevc_line_strong ( first + i * along, step, limit, edge );
		else
			hevc_line_weak ( first + i * along, step, limit, before [ 0 ] + before [ 1 ] < side, after [ 0 ] + after [ 1 ] < side, ( 1 << of.now.depth ) - 1, edge );

	}

}

void films::hevc_smooth_chroma ( hevc_decoder& of, int32_t x, int32_t y, bool lying, const hevc_edge& edge ) {

	int32_t stride = of.strides [ 1 ];
	int32_t step = lying ? stride : 1;
	int32_t along = lying ? 1 : stride;
	int32_t count = 4 >> ( lying ? of.shift_across : of.shift_down );
	int32_t most = ( 1 << of.now.depth ) - 1;

	for ( int32_t plane = 1; plane < 3; plane++ ) {

		int32_t given = edge.quant + of.look.offsets [ plane - 1 ];
		int32_t quant = of.now.chroma != 1 ? stock::min ( given, 51 ) : given < 30 ? given : given > 43 ? given - 6 : hevc_quants_chroma [ given - 30 ];
		int32_t limit = hevc_limits_t [ stock::clamp ( quant + 2 + edge.raise_t, 0, HEVC_LIMITS_T - 1 ) ] * ( 1 << ( of.now.depth - 8 ) );
		uint16_t* at = of.pictures [ of.current ].planes [ plane ].data ( ) + static_cast < int64_t > ( y >> of.shift_down ) * stride + ( x >> of.shift_across );

		for ( int32_t i = 0; i < count; i++, at += along ) {

			int32_t p0 = at [ -step ];
			int32_t q0 = at [ 0 ];
			int32_t change = stock::clamp ( ( ( ( q0 - p0 ) * 4 ) + at [ -step * 2 ] - at [ step ] + 4 ) >> 3, -limit, limit );

			if ( !edge.keep_before )
				at [ -step ] = static_cast < uint16_t > ( stock::clamp ( p0 + change, 0, most ) );

			if ( !edge.keep_after )
				at [ 0 ] = static_cast < uint16_t > ( stock::clamp ( q0 - change, 0, most ) );

		}

	}

}

void films::hevc_smooth_row ( hevc_decoder& of, int32_t row, bool lying ) {

	int32_t side = 1 << of.now.unit;
	int32_t first = row * side;
	int32_t last = stock::min ( first + side, of.now.height );
	int32_t apart = 8 << ( lying ? of.shift_down : of.shift_across );

	for ( int32_t y = lying && first == 0 ? 8 : first; y < last; y += lying ? 8 : 4 ) {

		for ( int32_t x = lying ? 0 : 8; x < of.now.width; x += lying ? 4 : 8 ) {

			hevc_edge edge = hevc_edge_at ( of, x, y, lying );

			if ( edge.strength == 0 )
				continue;

			hevc_smooth_luma ( of, x, y, lying, edge );

			if ( edge.strength == 2 && of.now.chroma != 0 && ( ( lying ? y : x ) & ( apart - 1 ) ) == 0 )
				hevc_smooth_chroma ( of, x, y, lying, edge );

		}

	}

}