#include "films/vp8/moving/moving.h"
#include "stock/essentials/basics/basics.h"

constinit const uint8_t films::vp8_near_odds [ VP8_NEAR_KINDS ] [ 3 ] = { { 147, 136, 18 }, { 106, 145, 1 }, { 179, 121, 1 }, { 223, 1, 34 }, { 208, 1, 1 } };

films::vp8_move films::vp8_bounds::hold ( const vp8_move& from ) const {

	return { stock::clamp ( from.row, top, bottom ), stock::clamp ( from.column, left, right ) };

}

void films::vp8_square_move ( vp8_decoder& of, int32_t x, int32_t y, vp8_square& out ) {

	image::webp_odds& in = of.frame.head;

	out.from = !in.flag ( of.head.last_odds ) ? vp8_source::LAST : in.flag ( of.head.golden_odds ) ? vp8_source::SPARE : vp8_source::GOLDEN;

	vp8_near near = vp8_near_find ( of, x, y, out.from );
	vp8_move made;

	if ( !in.flag ( near.odds [ 0 ] ) ) {

		out.still = true;

	} else if ( !in.flag ( near.odds [ 1 ] ) ) {

		made = near.nearest;

	} else if ( !in.flag ( near.odds [ 2 ] ) ) {

		made = near.near;

	} else if ( !in.flag ( near.odds [ 3 ] ) ) {

		made = vp8_move_read ( of, near.best );

	} else {

		vp8_pieces_read ( of, x, y, near.best, out );
		return;

	}

	for ( vp8_move& one : out.moves )
		one = made;

}

films::vp8_near films::vp8_near_find ( const vp8_decoder& of, int32_t x, int32_t y, vp8_source from ) {

	const vp8_square outside;
	const vp8_square* here = of.squares.data ( ) + y * of.frame.across + x;
	const vp8_square* beside [ 3 ] = { y > 0 ? here - of.frame.across : &outside, x > 0 ? here - 1 : &outside, x > 0 && y > 0 ? here - of.frame.across - 1 : &outside };
	const vp8_bounds bounds = { -( y + 1 ) * VP8_MOVE_EDGE, ( of.frame.down - y ) * VP8_MOVE_EDGE, -( x + 1 ) * VP8_MOVE_EDGE, ( of.frame.across - x ) * VP8_MOVE_EDGE };
	vp8_move found [ 4 ];
	int32_t counts [ 4 ] = { };
	int32_t last = 0;
	int32_t split = 0;
	vp8_near made;

	for ( int32_t i = 0; i < 3; i++ ) {

		const vp8_square& one = *beside [ i ];
		int32_t weight = i < 2 ? 2 : 1;

		if ( one.from == vp8_source::INSIDE )
			continue;

		split += one.pieces ? weight : 0;

		vp8_move by = one.moves [ VP8_BLOCKS - 1 ];

		if ( by == vp8_move ( ) ) {

			counts [ 0 ] += weight;
			continue;

		}

		if ( of.turned [ static_cast < int32_t > ( one.from ) ] != of.turned [ static_cast < int32_t > ( from ) ] )
			by = { -by.row, -by.column };

		if ( last == 0 || by != found [ last ] )
			found [ ++last ] = by;

		counts [ last ] += weight;

	}

	if ( counts [ 3 ] > 0 && found [ 3 ] == found [ 1 ] )
		counts [ 1 ]++;

	if ( counts [ 2 ] > counts [ 1 ] ) {

		stock::swap ( counts [ 1 ], counts [ 2 ] );
		stock::swap ( found [ 1 ], found [ 2 ] );

	}

	counts [ 3 ] = split;
	made.nearest = bounds.hold ( found [ 1 ] );
	made.near = bounds.hold ( found [ 2 ] );
	made.best = counts [ 1 ] >= counts [ 0 ] ? made.nearest : vp8_move ( );

	for ( int32_t i = 0; i < MOTION_WAYS; i++ )
		made.odds [ i ] = video::motion_way_odds [ counts [ i ] ] [ i ];

	return made;

}

void films::vp8_pieces_read ( vp8_decoder& of, int32_t x, int32_t y, const vp8_move& best, vp8_square& out ) {

	image::webp_odds& in = of.frame.head;
	const vp8_square outside;
	const vp8_square& above = y > 0 ? of.squares [ ( y - 1 ) * of.frame.across + x ] : outside;
	const vp8_square& left = x > 0 ? of.squares [ y * of.frame.across + x - 1 ] : outside;
	int32_t wide = 1;
	int32_t high = 1;

	out.pieces = true;
	out.small = !in.flag ( 110 );

	if ( !out.small ) {

		bool halves = in.flag ( 111 );
		bool across = halves && !in.flag ( 150 );

		wide = across ? 4 : 2;
		high = halves && !across ? 4 : 2;

	}

	for ( int32_t i = 0; i < VP8_BLOCKS; i++ ) {

		int32_t column = i % 4;
		int32_t row = i / 4;

		if ( column % wide != 0 || row % high != 0 ) {

			out.moves [ i ] = out.moves [ row / high * high * 4 + column / wide * wide ];
			continue;

		}

		const vp8_move& beside = column > 0 ? out.moves [ i - 1 ] : left.moves [ i + 3 ];
		const vp8_move& over = row > 0 ? out.moves [ i - 4 ] : above.moves [ i + 12 ];
		const uint8_t* odds = vp8_piece_odds ( beside, over );

		if ( !in.flag ( odds [ 0 ] ) )
			out.moves [ i ] = beside;
		else if ( !in.flag ( odds [ 1 ] ) )
			out.moves [ i ] = over;
		else
			out.moves [ i ] = in.flag ( odds [ 2 ] ) ? vp8_move_read ( of, best ) : vp8_move ( );

	}

}

const uint8_t* films::vp8_piece_odds ( const vp8_move& left, const vp8_move& above ) {

	bool left_still = left == vp8_move ( );

	if ( left == above )
		return vp8_near_odds [ left_still ? 4 : 3 ];

	return vp8_near_odds [ above == vp8_move ( ) ? 2 : left_still ? 1 : 0 ];

}

films::vp8_move films::vp8_move_read ( vp8_decoder& of, const vp8_move& from ) {

	vp8_move made = from;

	made.row += vp8_change_read ( of.frame.head, of.odds.moves [ 0 ] );
	made.column += vp8_change_read ( of.frame.head, of.odds.moves [ 1 ] );

	return made;

}

int32_t films::vp8_change_read ( image::webp_odds& in, const uint8_t* odds ) {

	int32_t size = 0;

	if ( in.flag ( odds [ 0 ] ) ) {

		const uint8_t* bits = odds + 9;

		for ( int32_t i = 0; i < 3; i++ )
			size |= in.flag ( bits [ i ] ) ? 1 << i : 0;

		for ( int32_t i = VP8_MOVE_BITS - 1; i > 3; i-- )
			size |= in.flag ( bits [ i ] ) ? 1 << i : 0;

		if ( size < 16 || in.flag ( bits [ 3 ] ) )
			size |= 8;

	} else {

		bool high = in.flag ( odds [ 2 ] );
		bool middle = in.flag ( odds [ high ? 6 : 3 ] );

		size = ( high ? 4 : 0 ) + ( middle ? 2 : 0 ) + ( in.flag ( odds [ ( high ? 7 : 4 ) + ( middle ? 1 : 0 ) ] ) ? 1 : 0 );

	}

	return size > 0 && in.flag ( odds [ 1 ] ) ? size * -2 : size * 2;

}