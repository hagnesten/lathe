#include "films/hevc/beside/beside.h"

bool films::hevc_beside_open ( const hevc_decoder& of, int32_t x, int32_t y, int32_t to_x, int32_t to_y ) {

	if ( to_x < 0 || to_y < 0 || to_x >= of.now.width || to_y >= of.now.height )
		return false;

	if ( hevc_turn_at ( of, to_x, to_y ) > hevc_turn_at ( of, x, y ) )
		return false;

	int32_t mine = hevc_tree_at ( of, x, y );
	int32_t theirs = hevc_tree_at ( of, to_x, to_y );

	return mine == theirs || ( of.trees [ mine ].address == of.trees [ theirs ].address && of.tiles [ mine ] == of.tiles [ theirs ] );

}

const films::hevc_spot* films::hevc_beside_left ( const hevc_decoder& of, const hevc_walk& in, int32_t x, int32_t y ) {

	if ( x > in.tree_x || hevc_beside_open ( of, x, y, x - 1, y ) )
		return &hevc_spot_at ( of, x - 1, y );

	return nullptr;

}

const films::hevc_spot* films::hevc_beside_above ( const hevc_decoder& of, const hevc_walk& in, int32_t x, int32_t y ) {

	if ( y > in.tree_y || hevc_beside_open ( of, x, y, x, y - 1 ) )
		return &hevc_spot_at ( of, x, y - 1 );

	return nullptr;

}

bool films::hevc_tiles_make ( hevc_decoder& of ) {

	const hevc_looks& look = of.look;
	int32_t across = of.now.across;
	int32_t down = of.now.down;
	int32_t lefts [ HEVC_PARTS_MOST + 1 ] = { };
	int32_t tops [ HEVC_PARTS_MOST + 1 ] = { };

	if ( look.columns > across || look.rows > down )
		return false;

	for ( int32_t i = 0; i < look.columns; i++ )
		lefts [ i + 1 ] = look.even ? ( i + 1 ) * across / look.columns : i == look.columns - 1 ? across : lefts [ i ] + look.widths [ i ];

	for ( int32_t i = 0; i < look.rows; i++ )
		tops [ i + 1 ] = look.even ? ( i + 1 ) * down / look.rows : i == look.rows - 1 ? down : tops [ i ] + look.heights [ i ];

	for ( int32_t i = 0; i < look.columns; i++ )
		if ( lefts [ i + 1 ] <= lefts [ i ] || lefts [ i + 1 ] > across )
			return false;

	for ( int32_t i = 0; i < look.rows; i++ )
		if ( tops [ i + 1 ] <= tops [ i ] || tops [ i + 1 ] > down )
			return false;

	int32_t place = 0;

	of.tile_order.resize ( across * down );
	of.tile_place.resize ( across * down );
	of.tiles.resize ( across * down );
	of.tile_left.resize ( across * down );
	of.tile_top.resize ( across * down );

	for ( int32_t row = 0; row < look.rows; row++ ) {

		for ( int32_t column = 0; column < look.columns; column++ ) {

			for ( int32_t y = tops [ row ]; y < tops [ row + 1 ]; y++ ) {

				for ( int32_t x = lefts [ column ]; x < lefts [ column + 1 ]; x++ ) {

					int32_t tree = y * across + x;

					of.tile_order [ place ] = tree;
					of.tile_place [ tree ] = place++;
					of.tiles [ tree ] = row * look.columns + column;
					of.tile_left [ tree ] = lefts [ column ];
					of.tile_top [ tree ] = tops [ row ];

				}

			}

		}

	}

	return true;

}

void films::hevc_turns_make ( hevc_decoder& of ) {

	int32_t inner = of.now.unit - of.now.turn_small;
	int32_t down = of.now.down << inner;

	of.turns_across = of.now.across << inner;
	of.turns.resize ( of.turns_across * down );

	for ( int32_t y = 0; y < down; y++ ) {

		for ( int32_t x = 0; x < of.turns_across; x++ ) {

			int32_t made = of.tile_place [ ( y >> inner ) * of.now.across + ( x >> inner ) ] << ( inner * 2 );

			for ( int32_t i = 0; i < inner; i++ )
				made |= ( ( x >> i ) & 1 ) << ( i * 2 ) | ( ( y >> i ) & 1 ) << ( i * 2 + 1 );

			of.turns [ y * of.turns_across + x ] = made;

		}

	}

}