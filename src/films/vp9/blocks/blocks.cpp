#include "films/vp9/blocks/blocks.h"
#include "films/vp9/edges/edges.h"
#include "films/vp9/levels/levels.h"
#include "films/vp9/moving/moving.h"
#include "films/vp9/shifting/shifting.h"
#include "films/vp9/tables/tables.h"
#include "films/vp9/turning/turning.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

void films::vp9_square_read ( vp9_decoder& of, vp9_tile& tile, int32_t row, int32_t col, int32_t size ) {

	if ( row >= of.rows || col >= of.cols || tile.problem )
		return;

	int32_t cells = vp9_wide_8 [ size ];
	int32_t half = cells >> 1;
	bool lower = row + half < of.rows;
	bool right = col + half < of.cols;
	int32_t order = size / 3 - 1;
	int32_t bit = 1 << ( 3 - order );
	int32_t above = 0;
	int32_t left = 0;
	int32_t kind = 3;

	for ( int32_t i = 0; i < cells; i++ ) {

		above |= of.above_partition.data ( ) [ col + i ];
		left |= tile.left_partition [ ( row + i ) & 7 ];

	}

	int32_t context = order * 4 + ( left & bit ? 2 : 0 ) + ( above & bit ? 1 : 0 );
	const uint8_t* chances = of.head.intra ? vp9_key_partition [ context ] : of.chances.partition [ context ];

	if ( lower && right )
		kind = vp9_take_tree ( tile.bits, vp9_tree_partition, chances );
	else if ( right )
		kind = vp9_take ( tile.bits, chances [ 1 ] ) ? 3 : 1;
	else if ( lower )
		kind = vp9_take ( tile.bits, chances [ 2 ] ) ? 3 : 2;

	tile.counts.partition [ context ] [ kind ]++;

	int32_t part = vp9_subsize [ kind ] [ size ];

	if ( part >= VP9_BLOCK_8X8 && vp9_plane_size [ part ] [ of.kept.across ] [ of.kept.down ] == VP9_NO_BLOCK ) {

		tile.problem = "a block has a shape its colors do not allow";
		return;

	}

	if ( part < VP9_BLOCK_8X8 || kind == 0 )
		vp9_block_read ( of, tile, row, col, part );
	else if ( kind == 1 ) {

		vp9_block_read ( of, tile, row, col, part );

		if ( lower )
			vp9_block_read ( of, tile, row + half, col, part );

	} else if ( kind == 2 ) {

		vp9_block_read ( of, tile, row, col, part );

		if ( right )
			vp9_block_read ( of, tile, row, col + half, part );

	} else {

		vp9_square_read ( of, tile, row, col, part );
		vp9_square_read ( of, tile, row, col + half, part );
		vp9_square_read ( of, tile, row + half, col, part );
		vp9_square_read ( of, tile, row + half, col + half, part );

	}

	if ( size != VP9_BLOCK_8X8 && kind == 3 )
		return;

	for ( int32_t i = 0; i < cells; i++ ) {

		of.above_partition.data ( ) [ col + i ] = static_cast < uint8_t > ( 15 / vp9_wide_4 [ part ] );
		tile.left_partition [ ( row + i ) & 7 ] = static_cast < uint8_t > ( 15 / vp9_high_4 [ part ] );

	}

}

void films::vp9_block_read ( vp9_decoder& of, vp9_tile& tile, int32_t row, int32_t col, int32_t size ) {

	if ( tile.problem )
		return;

	int32_t at = row * of.cols + col;
	vp9_block& block = of.blocks.data ( ) [ at ];
	int32_t* grid = of.grid.data ( );

	tile.row = row;
	tile.col = col;
	tile.now = &block;
	tile.above = row > 0 ? of.blocks.data ( ) + grid [ at - of.cols ] : nullptr;
	tile.left = col > tile.col_start ? of.blocks.data ( ) + grid [ at - 1 ] : nullptr;
	block = vp9_block { };
	block.size = static_cast < uint8_t > ( size );

	if ( of.head.intra )
		vp9_block_intra ( of, tile );
	else
		vp9_block_inter ( of, tile );

	for ( int32_t y = 0; y < vp9_high_8 [ size ] && row + y < of.rows; y++ )
		for ( int32_t x = 0; x < vp9_wide_8 [ size ] && col + x < of.cols; x++ )
			grid [ at + y * of.cols + x ] = at;

	vp9_block_fill ( of, tile );

	if ( tile.bits.over && !tile.problem )
		tile.problem = "a part of a frame ends too early";

}

void films::vp9_block_segment ( vp9_decoder& of, vp9_tile& tile ) {

	const vp9_head& head = of.head;
	vp9_block& block = *tile.now;
	int32_t wide = stock::min < int32_t > ( vp9_wide_8 [ block.size ], of.cols - tile.col );
	int32_t high = stock::min < int32_t > ( vp9_high_8 [ block.size ], of.rows - tile.row );
	int32_t guess = 7;

	if ( !head.segments || ( head.intra && !head.segment_map ) )
		return;

	for ( int32_t y = 0; !head.intra && y < high; y++ )
		for ( int32_t x = 0; x < wide; x++ )
			guess = stock::min < int32_t > ( guess, of.segments_before.data ( ) [ ( tile.row + y ) * of.cols + tile.col + x ] );

	bool same = !head.segment_map;

	if ( head.segment_map && head.segment_guess && !head.intra ) {

		int32_t context = tile.left_same [ tile.row & 7 ] + of.above_same.data ( ) [ tile.col ];

		same = vp9_take ( tile.bits, head.segment_same [ context ] );

		for ( int32_t x = 0; x < vp9_wide_8 [ block.size ]; x++ )
			of.above_same.data ( ) [ tile.col + x ] = same;

		for ( int32_t y = 0; y < vp9_high_8 [ block.size ]; y++ )
			tile.left_same [ ( tile.row + y ) & 7 ] = same;

	}

	block.segment = static_cast < uint8_t > ( same ? guess : vp9_take_tree ( tile.bits, vp9_tree_segment, head.segment_tree ) );

	for ( int32_t y = 0; head.segment_map && y < high; y++ )
		for ( int32_t x = 0; x < wide; x++ )
			of.segments.data ( ) [ ( tile.row + y ) * of.cols + tile.col + x ] = block.segment;

}

void films::vp9_block_skip ( vp9_decoder& of, vp9_tile& tile ) {

	if ( vp9_feature ( of, tile.now->segment, VP9_FEATURE_SKIP ) ) {

		tile.now->skip = true;
		return;

	}

	int32_t context = ( tile.above && tile.above->skip ? 1 : 0 ) + ( tile.left && tile.left->skip ? 1 : 0 );

	tile.now->skip = vp9_take ( tile.bits, of.chances.skip [ context ] );
	tile.counts.skip [ context ] [ tile.now->skip ]++;

}

void films::vp9_block_tx ( vp9_decoder& of, vp9_tile& tile, bool pick ) {

	int32_t most = vp9_tx_most [ tile.now->size ];

	if ( !pick || of.head.tx != VP9_SIZE_PICKED || tile.now->size < VP9_BLOCK_8X8 ) {

		tile.now->tx = static_cast < uint8_t > ( stock::min < int32_t > ( most, vp9_tx_of_mode [ of.head.tx ] ) );
		return;

	}

	int32_t above = tile.above && !tile.above->skip ? tile.above->tx : most;
	int32_t left = tile.left && !tile.left->skip ? tile.left->tx : most;

	if ( !tile.left )
		left = above;

	if ( !tile.above )
		above = left;

	int32_t context = above + left > most ? 1 : 0;
	int32_t tx = 0;

	if ( most == 1 ) {

		tx = vp9_take ( tile.bits, of.chances.tx_8 [ context ] [ 0 ] ) ? 1 : 0;
		tile.counts.tx_8 [ context ] [ tx ]++;

	} else if ( most == 2 ) {

		tx = vp9_take_tree ( tile.bits, vp9_tree_tx_16, of.chances.tx_16 [ context ] );
		tile.counts.tx_16 [ context ] [ tx ]++;

	} else {

		tx = vp9_take_tree ( tile.bits, vp9_tree_tx, of.chances.tx_32 [ context ] );
		tile.counts.tx_32 [ context ] [ tx ]++;

	}

	tile.now->tx = static_cast < uint8_t > ( tx );

}

void films::vp9_block_intra ( vp9_decoder& of, vp9_tile& tile ) {

	vp9_block& block = *tile.now;

	vp9_block_segment ( of, tile );
	vp9_block_skip ( of, tile );
	vp9_block_tx ( of, tile, true );

	int32_t wide = block.size < VP9_BLOCK_8X8 ? vp9_wide_4 [ block.size ] : 2;
	int32_t high = block.size < VP9_BLOCK_8X8 ? vp9_high_4 [ block.size ] : 2;

	for ( int32_t y = 0; y < 2; y += high )
		for ( int32_t x = 0; x < 2; x += wide ) {

			int32_t above = y > 0 ? block.parts [ x ] : tile.above ? tile.above->parts [ 2 + x ] : 0;
			int32_t left = x > 0 ? block.parts [ y * 2 ] : tile.left ? tile.left->parts [ 1 + y * 2 ] : 0;
			uint8_t mode = static_cast < uint8_t > ( vp9_take_tree ( tile.bits, vp9_tree_mode, vp9_key_y_mode [ above ] [ left ] ) );

			for ( int32_t i = 0; i < high; i++ )
				for ( int32_t j = 0; j < wide; j++ )
					block.parts [ ( y + i ) * 2 + x + j ] = mode;

		}

	block.mode = block.parts [ 3 ];
	tile.uv_mode = vp9_take_tree ( tile.bits, vp9_tree_mode, vp9_key_uv_mode [ block.mode ] );

}

bool films::vp9_block_is_inter ( vp9_decoder& of, vp9_tile& tile ) {

	int32_t segment = tile.now->segment;

	if ( vp9_feature ( of, segment, VP9_FEATURE_REF ) )
		return of.kept.values [ segment ] [ VP9_FEATURE_REF ] != 0;

	bool above = tile.above && tile.above->refs [ 0 ] <= 0;
	bool left = tile.left && tile.left->refs [ 0 ] <= 0;
	int32_t context = 0;

	if ( tile.above && tile.left )
		context = above && left ? 3 : above || left ? 1 : 0;
	else
		context = above || left ? 2 : 0;

	bool inter = vp9_take ( tile.bits, of.chances.is_inter [ context ] );

	tile.counts.is_inter [ context ] [ inter ]++;

	return inter;

}

void films::vp9_block_inter ( vp9_decoder& of, vp9_tile& tile ) {

	vp9_block_segment ( of, tile );
	vp9_block_skip ( of, tile );

	bool inter = vp9_block_is_inter ( of, tile );

	vp9_block_tx ( of, tile, !tile.now->skip || !inter );

	if ( !inter ) {

		vp9_block_parts ( of, tile );
		return;

	}

	vp9_block_refs ( of, tile );
	vp9_block_moves ( of, tile );

}

void films::vp9_block_parts ( vp9_decoder& of, vp9_tile& tile ) {

	const uint8_t groups [ 13 ] = { 0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 3 };
	vp9_block& block = *tile.now;
	int32_t wide = block.size < VP9_BLOCK_8X8 ? vp9_wide_4 [ block.size ] : 2;
	int32_t high = block.size < VP9_BLOCK_8X8 ? vp9_high_4 [ block.size ] : 2;
	int32_t group = groups [ block.size ];

	for ( int32_t y = 0; y < 2; y += high )
		for ( int32_t x = 0; x < 2; x += wide ) {

			uint8_t mode = static_cast < uint8_t > ( vp9_take_tree ( tile.bits, vp9_tree_mode, of.chances.y_mode [ group ] ) );

			tile.counts.y_mode [ group ] [ mode ]++;

			for ( int32_t i = 0; i < high; i++ )
				for ( int32_t j = 0; j < wide; j++ )
					block.parts [ ( y + i ) * 2 + x + j ] = mode;

		}

	block.mode = block.parts [ 3 ];
	tile.uv_mode = vp9_take_tree ( tile.bits, vp9_tree_mode, of.chances.uv_mode [ block.mode ] );
	tile.counts.uv_mode [ block.mode ] [ tile.uv_mode ]++;

}

int32_t films::vp9_context_mode ( const vp9_decoder& of, const vp9_tile& tile ) {

	const vp9_block* above = tile.above;
	const vp9_block* left = tile.left;
	int32_t fixed = of.head.fixed;

	if ( above && left ) {

		if ( above->refs [ 1 ] <= 0 && left->refs [ 1 ] <= 0 )
			return ( above->refs [ 0 ] == fixed ) != ( left->refs [ 0 ] == fixed ) ? 1 : 0;

		if ( above->refs [ 1 ] <= 0 )
			return 2 + ( above->refs [ 0 ] == fixed || above->refs [ 0 ] <= 0 ? 1 : 0 );

		if ( left->refs [ 1 ] <= 0 )
			return 2 + ( left->refs [ 0 ] == fixed || left->refs [ 0 ] <= 0 ? 1 : 0 );

		return 4;

	}

	const vp9_block* one = above ? above : left;

	if ( !one )
		return 1;

	return one->refs [ 1 ] > 0 ? 3 : one->refs [ 0 ] == fixed ? 1 : 0;

}

int32_t films::vp9_context_pair ( const vp9_decoder& of, const vp9_tile& tile ) {

	const vp9_block* above = tile.above;
	const vp9_block* left = tile.left;
	int32_t fixed = of.head.fixed;
	int32_t first = of.head.varied [ 0 ];
	int32_t second = of.head.varied [ 1 ];
	int32_t varied = of.head.bias [ fixed ] ? 0 : 1;

	if ( above && left && above->refs [ 0 ] > 0 && left->refs [ 0 ] > 0 ) {

		bool above_one = above->refs [ 1 ] <= 0;
		bool left_one = left->refs [ 1 ] <= 0;
		int32_t a = above->refs [ above_one ? 0 : varied ];
		int32_t l = left->refs [ left_one ? 0 : varied ];

		if ( a == l && second == a )
			return 0;

		if ( left_one && above_one ) {

			if ( ( a == fixed && l == first ) || ( l == fixed && a == first ) )
				return 4;

			return a == l ? 3 : 1;

		}

		if ( left_one || above_one ) {

			int32_t pair = left_one ? a : l;
			int32_t one = above_one ? a : l;

			if ( pair == second && one != second )
				return 1;

			return one == second && pair != second ? 2 : 4;

		}

		return a == l ? 4 : 2;

	}

	const vp9_block* one = above && above->refs [ 0 ] > 0 ? above : left && left->refs [ 0 ] > 0 ? left : nullptr;

	if ( !one )
		return 2;

	bool single = one->refs [ 1 ] <= 0;
	bool other = one->refs [ single ? 0 : varied ] != second;

	if ( above && left )
		return 1 + ( other ? 2 : 0 );

	return other ? single ? 3 : 4 : 0;

}

int32_t films::vp9_context_first ( const vp9_tile& tile ) {

	const vp9_block* above = tile.above && tile.above->refs [ 0 ] > 0 ? tile.above : nullptr;
	const vp9_block* left = tile.left && tile.left->refs [ 0 ] > 0 ? tile.left : nullptr;

	if ( above && left ) {

		bool above_one = above->refs [ 1 ] <= 0;
		bool left_one = left->refs [ 1 ] <= 0;
		bool a = above->refs [ 0 ] == 1 || above->refs [ 1 ] == 1;
		bool l = left->refs [ 0 ] == 1 || left->refs [ 1 ] == 1;

		if ( above_one && left_one )
			return ( a ? 2 : 0 ) + ( l ? 2 : 0 );

		if ( !above_one && !left_one )
			return a || l ? 2 : 1;

		bool single = above_one ? a : l;
		bool pair = above_one ? l : a;

		return ( single ? 3 : 0 ) + ( pair ? 1 : 0 );

	}

	const vp9_block* one = above ? above : left;

	if ( !one )
		return 2;

	if ( one->refs [ 1 ] <= 0 )
		return one->refs [ 0 ] == 1 ? 4 : 0;

	return one->refs [ 0 ] == 1 || one->refs [ 1 ] == 1 ? 2 : 1;

}

int32_t films::vp9_context_second ( const vp9_tile& tile ) {

	const vp9_block* above = tile.above && tile.above->refs [ 0 ] > 0 ? tile.above : nullptr;
	const vp9_block* left = tile.left && tile.left->refs [ 0 ] > 0 ? tile.left : nullptr;

	if ( above && left ) {

		bool above_one = above->refs [ 1 ] <= 0;
		bool left_one = left->refs [ 1 ] <= 0;
		bool a = above->refs [ 0 ] == 2 || above->refs [ 1 ] == 2;
		bool l = left->refs [ 0 ] == 2 || left->refs [ 1 ] == 2;

		if ( above_one && left_one ) {

			if ( above->refs [ 0 ] == 1 && left->refs [ 0 ] == 1 )
				return 3;

			if ( above->refs [ 0 ] == 1 )
				return l ? 4 : 0;

			if ( left->refs [ 0 ] == 1 )
				return a ? 4 : 0;

			return ( a ? 2 : 0 ) + ( l ? 2 : 0 );

		}

		if ( !above_one && !left_one ) {

			if ( above->refs [ 0 ] == left->refs [ 0 ] && above->refs [ 1 ] == left->refs [ 1 ] )
				return a ? 3 : 0;

			return 2;

		}

		int32_t single = above_one ? above->refs [ 0 ] : left->refs [ 0 ];
		bool pair = above_one ? l : a;

		if ( single == 2 )
			return pair ? 4 : 3;

		if ( single == 3 )
			return pair ? 1 : 0;

		return pair ? 3 : 1;

	}

	const vp9_block* one = above ? above : left;

	if ( !one )
		return 2;

	bool golden = one->refs [ 0 ] == 2 || one->refs [ 1 ] == 2;

	if ( tile.above && tile.left ) {

		if ( one->refs [ 1 ] > 0 )
			return golden ? 3 : 1;

		return one->refs [ 0 ] == 1 ? 3 : golden ? 4 : 0;

	}

	if ( one->refs [ 1 ] > 0 )
		return golden ? 3 : 0;

	return one->refs [ 0 ] == 1 ? 2 : golden ? 4 : 0;

}

void films::vp9_block_refs ( vp9_decoder& of, vp9_tile& tile ) {

	vp9_block& block = *tile.now;
	const vp9_head& head = of.head;

	if ( vp9_feature ( of, block.segment, VP9_FEATURE_REF ) ) {

		block.refs [ 0 ] = static_cast < int8_t > ( of.kept.values [ block.segment ] [ VP9_FEATURE_REF ] );
		return;

	}

	bool two = head.references == vp9_references::TWO;

	if ( head.references == vp9_references::PICKED ) {

		int32_t context = vp9_context_mode ( of, tile );

		two = vp9_take ( tile.bits, of.chances.comp_mode [ context ] );
		tile.counts.comp_mode [ context ] [ two ]++;

	}

	if ( two ) {

		int32_t context = vp9_context_pair ( of, tile );
		bool second = vp9_take ( tile.bits, of.chances.comp_ref [ context ] );
		int32_t at = head.bias [ head.fixed ] ? 1 : 0;

		tile.counts.comp_ref [ context ] [ second ]++;
		block.refs [ at ] = static_cast < int8_t > ( head.fixed );
		block.refs [ 1 - at ] = static_cast < int8_t > ( head.varied [ second ] );
		return;

	}

	int32_t context = vp9_context_first ( tile );
	bool later = vp9_take ( tile.bits, of.chances.single_ref [ context ] [ 0 ] );

	tile.counts.single_ref [ context ] [ 0 ] [ later ]++;
	block.refs [ 0 ] = 1;

	if ( !later )
		return;

	context = vp9_context_second ( tile );

	bool last = vp9_take ( tile.bits, of.chances.single_ref [ context ] [ 1 ] );

	tile.counts.single_ref [ context ] [ 1 ] [ last ]++;
	block.refs [ 0 ] = last ? 3 : 2;

}

int32_t films::vp9_block_way ( vp9_decoder& of, vp9_tile& tile ) {

	int32_t way = vp9_take_tree ( tile.bits, vp9_tree_inter_mode, of.chances.inter_mode [ tile.mode_context ] );

	tile.counts.inter_mode [ tile.mode_context ] [ way ]++;

	return VP9_MODE_NEAREST + way;

}

void films::vp9_block_moves ( vp9_decoder& of, vp9_tile& tile ) {

	vp9_block& block = *tile.now;
	int32_t lists = block.refs [ 1 ] > 0 ? 2 : 1;
	bool small = block.size < VP9_BLOCK_8X8;
	int32_t context = 0;

	for ( int32_t list = 0; list < lists; list++ ) {

		vp9_moves_find ( of, tile, block.refs [ list ], -1 );
		vp9_moves_best ( of, tile, list );

		if ( list == 0 )
			context = tile.mode_context;

	}

	tile.mode_context = context;

	if ( vp9_feature ( of, block.segment, VP9_FEATURE_SKIP ) ) {

		block.mode = VP9_MODE_ZERO;

		if ( small ) {

			tile.problem = "a block without levels is too small";
			return;

		}

	} else if ( !small )
		block.mode = static_cast < uint8_t > ( vp9_block_way ( of, tile ) );

	block.filter = static_cast < uint8_t > ( of.head.filter );

	if ( of.head.filter == VP9_FILTER_PICKED ) {

		int32_t above = tile.above && tile.above->refs [ 0 ] > 0 ? tile.above->filter : 3;
		int32_t left = tile.left && tile.left->refs [ 0 ] > 0 ? tile.left->filter : 3;
		int32_t near = left == above ? left : left == 3 ? above : above == 3 ? left : 3;

		block.filter = static_cast < uint8_t > ( vp9_take_tree ( tile.bits, vp9_tree_filter, of.chances.filter [ near ] ) );
		tile.counts.filter [ near ] [ block.filter ]++;

	}

	int32_t wide = small ? vp9_wide_4 [ block.size ] : 2;
	int32_t high = small ? vp9_high_4 [ block.size ] : 2;

	for ( int32_t y = 0; y < 2; y += high )
		for ( int32_t x = 0; x < 2; x += wide ) {

			if ( small ) {

				tile.mode_context = context;
				block.mode = static_cast < uint8_t > ( vp9_block_way ( of, tile ) );

				for ( int32_t list = 0; list < lists && ( block.mode == VP9_MODE_NEAREST || block.mode == VP9_MODE_NEAR ); list++ )
					vp9_moves_part ( of, tile, y * 2 + x, list );

			}

			for ( int32_t list = 0; list < lists; list++ ) {

				vp9_move move;

				if ( block.mode == VP9_MODE_NEW )
					vp9_move_read ( of, tile, list, move );
				else if ( block.mode == VP9_MODE_NEAREST )
					move = tile.nearest [ list ];
				else if ( block.mode == VP9_MODE_NEAR )
					move = tile.near [ list ];

				for ( int32_t i = 0; i < high; i++ )
					for ( int32_t j = 0; j < wide; j++ )
						block.moves [ list ] [ ( y + i ) * 2 + x + j ] = move;

			}

		}

}

void films::vp9_block_fill ( vp9_decoder& of, vp9_tile& tile ) {

	vp9_block& block = *tile.now;
	bool inter = block.refs [ 0 ] > 0;
	bool small = block.size < VP9_BLOCK_8X8;
	int32_t found = 0;

	for ( int32_t plane = 0; inter && plane < 3 && !tile.problem; plane++ ) {

		int32_t across = plane > 0 ? of.kept.across : 0;
		int32_t down = plane > 0 ? of.kept.down : 0;
		int32_t size = vp9_plane_size [ small ? VP9_BLOCK_8X8 : block.size ] [ across ] [ down ];
		int32_t wide = vp9_wide_4 [ size ];
		int32_t high = vp9_high_4 [ size ];
		int32_t x = ( tile.col * 8 ) >> across;
		int32_t y = ( tile.row * 8 ) >> down;

		if ( small ) {

			for ( int32_t i = 0; i < high; i++ )
				for ( int32_t j = 0; j < wide; j++ )
					vp9_shift ( of, tile, plane, x + j * 4, y + i * 4, 4, 4, i * wide + j );

		} else {

			int32_t end_across = ( ( of.cols * 8 ) >> across ) - x;
			int32_t end_down = ( ( of.rows * 8 ) >> down ) - y;

			vp9_shift ( of, tile, plane, x, y, stock::min ( wide * 4, ( end_across + 7 ) & ~7 ), stock::min ( high * 4, ( end_down + 7 ) & ~7 ), 0 );

		}

	}

	for ( int32_t plane = 0; plane < 3 && !tile.problem; plane++ )
		vp9_plane_fill ( of, tile, plane, found );

	if ( inter && !small && found == 0 )
		block.skip = true;

}

void films::vp9_plane_fill ( vp9_decoder& of, vp9_tile& tile, int32_t plane, int32_t& found ) {

	const uint8_t types [ 14 ] = { 0, 1, 2, 0, 3, 1, 2, 2, 1, 3, 0, 0, 0, 0 };
	const vp9_block& block = *tile.now;
	vp9_picture& now = of.pictures [ of.now ];
	bool inter = block.refs [ 0 ] > 0;
	bool small = block.size < VP9_BLOCK_8X8;
	int32_t across = plane > 0 ? of.kept.across : 0;
	int32_t down = plane > 0 ? of.kept.down : 0;
	int32_t size = vp9_plane_size [ small ? VP9_BLOCK_8X8 : block.size ] [ across ] [ down ];
	int32_t wide = vp9_wide_4 [ size ];
	int32_t high = vp9_high_4 [ size ];
	int32_t left_at = ( ( tile.row & 7 ) * 2 ) >> down;
	uint8_t* above = of.above_full [ plane ].data ( ) + ( ( tile.col * 2 ) >> across );
	uint8_t* left = tile.left_full [ plane ] + left_at;

	if ( block.skip ) {

		stock::bytes_fill ( above, 0, wide );
		stock::bytes_fill ( left, 0, high );

		if ( inter )
			return;

	}

	int32_t tx = plane == 0 ? block.tx : small ? 0 : stock::min < int32_t > ( block.tx, vp9_tx_most [ size ] );
	int32_t step = 1 << tx;
	int32_t end_across = stock::min ( wide, ( ( of.cols * 2 ) >> across ) - ( ( tile.col * 2 ) >> across ) );
	int32_t end_down = stock::min ( high, ( ( of.rows * 2 ) >> down ) - ( ( tile.row * 2 ) >> down ) );
	int64_t stride = now.strides [ plane ];
	uint16_t* pixels = now.planes [ plane ].data ( ) + ( ( tile.row * 8 ) >> down ) * stride + ( ( tile.col * 8 ) >> across );
	vp9_edge edge;

	edge.stride = stride;
	edge.log = tx + 2;
	edge.depth = of.kept.depth;

	for ( int32_t y = 0; y < end_down; y += step )
		for ( int32_t x = 0; x < end_across; x += step ) {

			int32_t mode = plane > 0 ? tile.uv_mode : small && !inter ? block.parts [ y * 2 + x ] : block.mode;
			uint16_t* at = pixels + y * 4 * stride + x * 4;

			if ( !inter ) {

				edge.at = at;
				edge.above = tile.above || y > 0;
				edge.left = tile.left || x > 0;
				edge.beyond = x + step < wide;
				edge.across = ( ( ( of.cols * 8 ) >> across ) - ( ( tile.col * 8 ) >> across ) ) - x * 4 - 1;
				edge.down = ( ( ( of.rows * 8 ) >> down ) - ( ( tile.row * 8 ) >> down ) ) - y * 4 - 1;
				vp9_edge_guess ( edge, mode );

			}

			if ( block.skip )
				continue;

			int32_t type = plane > 0 || tx == 3 || ( tx == 0 && ( of.head.lossless || inter ) ) ? 0 : types [ mode ];
			int32_t up = 0;
			int32_t side = 0;

			for ( int32_t i = 0; i < step; i++ ) {

				up |= above [ x + i ];
				side |= left [ y + i ];

			}

			int32_t count = vp9_levels_read ( of, tile, plane, tx, type, up + side );

			for ( int32_t i = 0; i < step; i++ ) {

				above [ x + i ] = count > 0 && x + i < end_across ? 1 : 0;
				left [ y + i ] = count > 0 && y + i < end_down ? 1 : 0;

			}

			if ( count == 0 )
				continue;

			found++;
			vp9_turn ( tile.levels, tx + 2, of.head.lossless ? VP9_TURN_LOSSLESS : type, tile.last_row, tile.last_col, at, stride, of.kept.depth );

			for ( int32_t j = 0; j <= tile.last_col; j++ )
				for ( int32_t i = 0; i <= tile.last_row; i++ )
					tile.levels [ ( j << ( tx + 2 ) ) + i ] = 0;

		}

	for ( int32_t x = end_across; x < wide && !block.skip; x++ )
		above [ x ] = 0;

	for ( int32_t y = end_down; y < high && !block.skip; y++ )
		left [ y ] = 0;

}