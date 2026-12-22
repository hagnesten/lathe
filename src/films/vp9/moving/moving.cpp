#include "films/vp9/moving/moving.h"
#include "films/vp9/tables/tables.h"
#include "stock/essentials/basics/basics.h"

const films::vp9_block* films::vp9_near_block ( const vp9_decoder& of, const vp9_tile& tile, int32_t down, int32_t across ) {

	int32_t row = tile.row + down;
	int32_t col = tile.col + across;

	if ( row < 0 || row >= of.rows || col < tile.col_start || col >= tile.col_end )
		return nullptr;

	return of.blocks.data ( ) + of.grid.data ( ) [ row * of.cols + col ];

}

bool films::vp9_move_same ( const vp9_move& a, const vp9_move& b ) {

	return a.row == b.row && a.col == b.col;

}

films::vp9_move films::vp9_move_clamp ( const vp9_decoder& of, const vp9_tile& tile, vp9_move move, int32_t border ) {

	int32_t high = vp9_high_8 [ tile.now->size ];
	int32_t wide = vp9_wide_8 [ tile.now->size ];

	move.row = static_cast < int16_t > ( stock::clamp < int32_t > ( move.row, -tile.row * 64 - border, ( of.rows - high - tile.row ) * 64 + border ) );
	move.col = static_cast < int16_t > ( stock::clamp < int32_t > ( move.col, -tile.col * 64 - border, ( of.cols - wide - tile.col ) * 64 + border ) );

	return move;

}

bool films::vp9_move_small ( const vp9_move& move ) {

	int32_t row = move.row < 0 ? -move.row : move.row;
	int32_t col = move.col < 0 ? -move.col : move.col;

	return ( row >> 3 ) < VP9_MOVE_LARGE && ( col >> 3 ) < VP9_MOVE_LARGE;

}

void films::vp9_move_add ( vp9_tile& tile, const vp9_move& move ) {

	if ( tile.found_count >= 2 || ( tile.found_count == 1 && vp9_move_same ( move, tile.found [ 0 ] ) ) )
		return;

	tile.found [ tile.found_count++ ] = move;

}

void films::vp9_move_add_same ( vp9_tile& tile, const vp9_block& from, int32_t ref ) {

	if ( from.refs [ 0 ] == ref )
		vp9_move_add ( tile, from.moves [ 0 ] [ 3 ] );
	else if ( from.refs [ 1 ] == ref )
		vp9_move_add ( tile, from.moves [ 1 ] [ 3 ] );

}

void films::vp9_move_add_other ( const vp9_decoder& of, vp9_tile& tile, const vp9_block& from, int32_t ref ) {

	bool same = vp9_move_same ( from.moves [ 0 ] [ 3 ], from.moves [ 1 ] [ 3 ] );

	for ( int32_t i = 0; i < 2; i++ ) {

		int32_t other = from.refs [ i ];

		if ( other <= 0 || other == ref || ( i == 1 && same ) )
			continue;

		vp9_move move = from.moves [ i ] [ 3 ];

		if ( of.head.bias [ other ] != of.head.bias [ ref ] ) {

			move.row = static_cast < int16_t > ( -move.row );
			move.col = static_cast < int16_t > ( -move.col );

		}

		vp9_move_add ( tile, move );

	}

}

void films::vp9_moves_find ( const vp9_decoder& of, vp9_tile& tile, int32_t ref, int32_t part ) {

	const uint8_t weights [ 14 ] = { 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 0, 0, 3, 1 };
	const uint8_t contexts [ 19 ] = { 2, 3, 4, 1, 3, 0, 0, 0, 0, 5, 5, 0, 5, 0, 0, 0, 0, 0, 6 };
	const uint8_t parts [ 4 ] [ 2 ] = { { 1, 2 }, { 1, 3 }, { 3, 2 }, { 3, 3 } };
	const int8_t ( &places ) [ 8 ] [ 2 ] = vp9_near_places [ tile.now->size ];
	const vp9_block* near [ 8 ] = { };
	const vp9_block* before = of.use_before ? of.blocks_before.data ( ) + of.grid_before.data ( ) [ tile.row * of.cols + tile.col ] : nullptr;
	int32_t weight = 0;
	bool any = false;

	tile.found [ 0 ] = vp9_move { };
	tile.found [ 1 ] = vp9_move { };
	tile.found_count = 0;

	for ( int32_t i = 0; i < 8; i++ ) {

		near [ i ] = vp9_near_block ( of, tile, places [ i ] [ 0 ], places [ i ] [ 1 ] );

		if ( !near [ i ] )
			continue;

		any = true;

		if ( i >= 2 ) {

			vp9_move_add_same ( tile, *near [ i ], ref );
			continue;

		}

		int32_t at = part >= 0 ? parts [ part ] [ places [ i ] [ 1 ] == 0 ? 1 : 0 ] : 3;

		weight += weights [ near [ i ]->mode ];

		if ( near [ i ]->refs [ 0 ] == ref )
			vp9_move_add ( tile, near [ i ]->moves [ 0 ] [ at ] );
		else if ( near [ i ]->refs [ 1 ] == ref )
			vp9_move_add ( tile, near [ i ]->moves [ 1 ] [ at ] );

	}

	tile.mode_context = contexts [ weight ];

	if ( before && tile.found_count < 2 )
		vp9_move_add_same ( tile, *before, ref );

	for ( int32_t i = 0; any && i < 8 && tile.found_count < 2; i++ )
		if ( near [ i ] )
			vp9_move_add_other ( of, tile, *near [ i ], ref );

	if ( before && tile.found_count < 2 )
		vp9_move_add_other ( of, tile, *before, ref );

	for ( vp9_move& one : tile.found )
		one = vp9_move_clamp ( of, tile, one, VP9_MOVE_BORDER );

}

void films::vp9_moves_best ( const vp9_decoder& of, vp9_tile& tile, int32_t list ) {

	for ( vp9_move& one : tile.found ) {

		if ( !of.head.fine_moves || !vp9_move_small ( one ) ) {

			if ( one.row & 1 )
				one.row = static_cast < int16_t > ( one.row + ( one.row > 0 ? -1 : 1 ) );

			if ( one.col & 1 )
				one.col = static_cast < int16_t > ( one.col + ( one.col > 0 ? -1 : 1 ) );

		}

		one = vp9_move_clamp ( of, tile, one, VP9_MOVE_FAR );

	}

	tile.nearest [ list ] = tile.found [ 0 ];
	tile.near [ list ] = tile.found [ 1 ];
	tile.best [ list ] = tile.found [ 0 ];

}

void films::vp9_moves_part ( const vp9_decoder& of, vp9_tile& tile, int32_t part, int32_t list ) {

	const vp9_move* before = tile.now->moves [ list ];
	vp9_move two [ 2 ];
	int32_t count = 0;

	vp9_moves_find ( of, tile, tile.now->refs [ list ], part );

	if ( part == 0 ) {

		tile.nearest [ list ] = tile.found [ 0 ];
		tile.near [ list ] = tile.found [ 1 ];
		return;

	}

	two [ count++ ] = before [ part == 3 ? 2 : 0 ];

	for ( int32_t i = 1; part == 3 && i >= 0 && count < 2; i-- )
		if ( !vp9_move_same ( before [ i ], two [ 0 ] ) )
			two [ count++ ] = before [ i ];

	for ( int32_t i = 0; i < 2 && count < 2; i++ )
		if ( !vp9_move_same ( tile.found [ i ], two [ 0 ] ) )
			two [ count++ ] = tile.found [ i ];

	tile.nearest [ list ] = two [ 0 ];
	tile.near [ list ] = two [ 1 ];

}

void films::vp9_move_read ( vp9_decoder& of, vp9_tile& tile, int32_t list, vp9_move& out ) {

	bool fine = of.head.fine_moves && vp9_move_small ( tile.best [ list ] );
	int32_t joint = vp9_take_tree ( tile.bits, vp9_tree_quarter, of.chances.mv_joint );
	int32_t row = 0;
	int32_t col = 0;

	tile.counts.mv_joint [ joint ]++;

	if ( joint & 2 )
		row = vp9_move_part_read ( of, tile, 0, fine );

	if ( joint & 1 )
		col = vp9_move_part_read ( of, tile, 1, fine );

	out.row = static_cast < int16_t > ( tile.best [ list ].row + row );
	out.col = static_cast < int16_t > ( tile.best [ list ].col + col );

}

int32_t films::vp9_move_part_read ( vp9_decoder& of, vp9_tile& tile, int32_t way, bool fine ) {

	const vp9_chances& chances = of.chances;
	vp9_counts& counts = tile.counts;
	bool minus = vp9_take ( tile.bits, chances.mv_sign [ way ] );
	int32_t kind = vp9_take_tree ( tile.bits, vp9_tree_class, chances.mv_class [ way ] );
	int32_t whole = 0;
	int32_t size = 0;

	counts.mv_sign [ way ] [ minus ]++;
	counts.mv_class [ way ] [ kind ]++;

	if ( kind == 0 ) {

		whole = vp9_take ( tile.bits, chances.mv_class0 [ way ] ) ? 1 : 0;

		int32_t part = vp9_take_tree ( tile.bits, vp9_tree_quarter, chances.mv_class0_fr [ way ] [ whole ] );
		int32_t last = !fine || vp9_take ( tile.bits, chances.mv_class0_hp [ way ] ) ? 1 : 0;

		counts.mv_class0 [ way ] [ whole ]++;
		counts.mv_class0_fr [ way ] [ whole ] [ part ]++;
		counts.mv_class0_hp [ way ] [ last ]++;
		size = ( ( whole << 3 ) | ( part << 1 ) | last ) + 1;

	} else {

		for ( int32_t i = 0; i < kind; i++ ) {

			int32_t bit = vp9_take ( tile.bits, chances.mv_bits [ way ] [ i ] ) ? 1 : 0;

			counts.mv_bits [ way ] [ i ] [ bit ]++;
			whole |= bit << i;

		}

		int32_t part = vp9_take_tree ( tile.bits, vp9_tree_quarter, chances.mv_fr [ way ] );
		int32_t last = !fine || vp9_take ( tile.bits, chances.mv_hp [ way ] ) ? 1 : 0;

		counts.mv_fr [ way ] [ part ]++;
		counts.mv_hp [ way ] [ last ]++;
		size = ( 2 << ( kind + 2 ) ) + ( ( whole << 3 ) | ( part << 1 ) | last ) + 1;

	}

	return minus ? -size : size;

}