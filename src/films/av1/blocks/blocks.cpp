#include "films/av1/blocks/blocks.h"
#include "films/av1/choosing/choosing.h"
#include "films/av1/heading/heading.h"
#include "films/av1/moving/moving.h"
#include "films/av1/pairing/pairing.h"
#include "films/av1/placing/placing.h"
#include "films/av1/tables/filters/filters.h"
#include "films/av1/tables/quants/quants.h"
#include "films/av1/tables/shapes/shapes.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

void films::av1_tile_open ( const av1_decoder& of, av1_tile& tile, const uint8_t* bytes, int64_t size, int32_t index ) {

	const av1_head& head = of.head;
	int32_t row = index / head.tile_cols;
	int32_t col = index % head.tile_cols;

	tile.problem = nullptr;
	tile.row_start = head.row_starts [ row ];
	tile.row_end = head.row_starts [ row + 1 ];
	tile.col_start = head.col_starts [ col ];
	tile.col_end = head.col_starts [ col + 1 ];
	tile.quant = head.quant;
	tile.chances = of.chances;
	av1_bits_open ( tile.bits, bytes, size, head.still_chances );

	for ( int8_t& one : tile.smooth )
		one = 0;

	for ( av1_mend& one : tile.mend_near ) {

		const int8_t taps [ 3 ] = { 3, -7, 15 };

		one = av1_mend { };

		for ( int32_t i = 0; i < 6; i++ )
			one.taps [ i / 3 ] [ i % 3 ] = taps [ i % 3 ];

		one.boxes [ 0 ] = -32;
		one.boxes [ 1 ] = 31;

	}

	int32_t room = head.cols + AV1_SQUARE_CELLS;

	for ( int32_t i = 0; i < 3; i++ ) {

		tile.above_levels [ i ].fill ( room, 0 );
		tile.above_signs [ i ].fill ( room, 0 );

	}

	tile.above_same.fill ( room, 0 );
	tile.above_sizes.fill ( room, 64 );

	if ( head.screen )
		for ( stock::list < uint16_t >& one : tile.above_colors )
			one.fill ( static_cast < int64_t > ( room ) * 8, 0 );

}

void films::av1_tile_run ( av1_decoder& of, av1_tile& tile ) {

	int32_t size = of.sequence.large ? AV1_BLOCK_128X128 : AV1_BLOCK_64X64;
	int32_t step = av1_wide_4 [ size ];

	for ( int32_t row = tile.row_start; row < tile.row_end; row += step ) {

		stock::bytes_zero ( tile.left_levels, sizeof ( tile.left_levels ) );
		stock::bytes_zero ( tile.left_signs, sizeof ( tile.left_signs ) );
		stock::bytes_zero ( tile.left_same, sizeof ( tile.left_same ) );
		stock::bytes_fill ( tile.left_sizes, 64, sizeof ( tile.left_sizes ) );

		for ( int32_t col = tile.col_start; col < tile.col_end; col += step ) {

			tile.steps_due = of.head.quant_steps;
			av1_done_clear ( of, tile, row, col );

			if ( of.head.mends )
				av1_mend_square ( of, tile, row, col );

			av1_part ( of, tile, row, col, size );

			if ( av1_bits_over ( tile.bits ) && !tile.problem )
				tile.problem = "a tile of an AV1 frame ends too early";

			if ( tile.problem )
				return;

		}

	}

}

void films::av1_done_clear ( const av1_decoder& of, av1_tile& tile, int32_t row, int32_t col ) {

	int32_t step = of.sequence.large ? 32 : 16;

	for ( int32_t plane = 0; plane < 3; plane++ ) {

		int32_t across = plane ? of.sequence.across : 0;
		int32_t down = plane ? of.sequence.down : 0;
		int32_t wide = stock::min ( ( tile.col_end - col ) >> across, ( step >> across ) + 1 );
		int32_t high = stock::min ( ( tile.row_end - row ) >> down, step >> down );
		uint64_t* lines = tile.done [ plane ];

		lines [ 0 ] = ( static_cast < uint64_t > ( 2 ) << wide ) - 1;

		for ( int32_t i = 0; i <= step >> down; i++ )
			lines [ i + 1 ] = i < high ? 1 : 0;

	}

}

void films::av1_mend_square ( av1_decoder& of, av1_tile& tile, int32_t row, int32_t col ) {

	const av1_head& head = of.head;
	int32_t step = of.sequence.large ? 32 : 16;

	for ( int32_t plane = 0; plane < ( of.sequence.gray ? 1 : 3 ); plane++ ) {

		if ( head.mend [ plane ] == av1_mend_kind::NONE )
			continue;

		int32_t across = plane ? of.sequence.across : 0;
		int32_t down = plane ? of.sequence.down : 0;
		int32_t unit = 1 << head.mend_shift [ plane ];
		int32_t over = ( 4 >> across ) * ( head.shrink > 8 ? head.shrink : 1 );
		int32_t under = unit * ( head.shrink > 8 ? 8 : 1 );
		int32_t top = ( row * ( 4 >> down ) + unit - 1 ) / unit;
		int32_t bottom = stock::min ( of.mend_rows [ plane ], ( ( row + step ) * ( 4 >> down ) + unit - 1 ) / unit );
		int32_t left = ( col * over + under - 1 ) / under;
		int32_t right = stock::min ( of.mend_cols [ plane ], ( ( col + step ) * over + under - 1 ) / under );

		for ( int32_t y = top; y < bottom; y++ )
			for ( int32_t x = left; x < right; x++ )
				av1_mend_read ( of, tile, plane, of.mends [ plane ].data ( ) [ y * of.mend_cols [ plane ] + x ] );

	}

}

void films::av1_mend_read ( const av1_decoder& of, av1_tile& tile, int32_t plane, av1_mend& to ) {

	const int8_t least [ 3 ] = { -5, -23, -17 };
	const int8_t most [ 3 ] = { 10, 8, 46 };
	av1_bits& bits = tile.bits;
	av1_mend& near = tile.mend_near [ plane ];

	to = av1_mend { };

	if ( of.head.mend [ plane ] == av1_mend_kind::WIENER )
		to.kind = av1_flag ( bits, tile.chances.wiener ) ? av1_mend_kind::WIENER : av1_mend_kind::NONE;
	else if ( of.head.mend [ plane ] == av1_mend_kind::BOXES )
		to.kind = av1_flag ( bits, tile.chances.boxed ) ? av1_mend_kind::BOXES : av1_mend_kind::NONE;
	else
		to.kind = static_cast < av1_mend_kind > ( av1_take ( bits, tile.chances.mended, 3 ) );

	if ( to.kind == av1_mend_kind::WIENER )
		for ( int32_t pass = 0; pass < 2; pass++ )
			for ( int32_t i = plane ? 1 : 0; i < 3; i++ ) {

				int32_t value = av1_number_near ( bits, least [ i ], most [ i ] + 1, i + 1, near.taps [ pass ] [ i ] );

				to.taps [ pass ] [ i ] = static_cast < int8_t > ( value );
				near.taps [ pass ] [ i ] = static_cast < int8_t > ( value );

			}

	if ( to.kind != av1_mend_kind::BOXES )
		return;

	to.set = static_cast < uint8_t > ( av1_number ( bits, 4 ) );

	int32_t first = av1_box_sets [ to.set ] [ 0 ] ? av1_number_near ( bits, -96, 32, 4, near.boxes [ 0 ] ) : 0;
	int32_t second = av1_box_sets [ to.set ] [ 2 ] ? av1_number_near ( bits, -32, 96, 4, near.boxes [ 1 ] ) : stock::clamp ( 128 - first, -32, 95 );

	to.boxes [ 0 ] = static_cast < int8_t > ( first );
	to.boxes [ 1 ] = static_cast < int8_t > ( second );
	near.boxes [ 0 ] = to.boxes [ 0 ];
	near.boxes [ 1 ] = to.boxes [ 1 ];

}

int32_t films::av1_part_read ( const av1_decoder& of, av1_tile& tile, int32_t row, int32_t col, int32_t size ) {

	int32_t log = av1_wide_log [ size ];
	int32_t half = 1 << ( log - 1 );
	bool rows = row + half < of.head.rows;
	bool cols = col + half < of.head.cols;
	const av1_block* above = row > tile.row_start ? av1_block_at ( of, row - 1, col ) : nullptr;
	const av1_block* left = col > tile.col_start ? av1_block_at ( of, row, col - 1 ) : nullptr;
	int32_t near = ( left && av1_high_log [ left->size ] < log ? 2 : 0 ) + ( above && av1_wide_log [ above->size ] < log ? 1 : 0 );
	uint16_t* chances = log == 1 ? tile.chances.split_8 [ near ] : log == 5 ? tile.chances.split_128 [ near ] : tile.chances.split_more [ log - 2 ] [ near ];

	if ( rows && cols )
		return av1_take ( tile.bits, chances, log == 1 ? 4 : log == 5 ? 8 : 10 );

	if ( !rows && !cols )
		return AV1_SPLIT_FOUR;

	const uint8_t across [ 6 ] = { 2, 3, 4, 6, 7, 9 };
	const uint8_t down [ 6 ] = { 1, 3, 4, 5, 6, 8 };
	uint32_t chance = 0;

	for ( int32_t i = 0; i < ( log == 5 ? 5 : 6 ); i++ ) {

		int32_t at = cols ? across [ i ] : down [ i ];

		chance += static_cast < uint32_t > ( chances [ at ] - chances [ at - 1 ] );

	}

	return av1_flag_plain ( tile.bits, chance ) ? AV1_SPLIT_FOUR : cols ? AV1_SPLIT_ACROSS : AV1_SPLIT_DOWN;

}

void films::av1_part ( av1_decoder& of, av1_tile& tile, int32_t row, int32_t col, int32_t size ) {

	const av1_head& head = of.head;

	if ( row >= head.rows || col >= head.cols || tile.problem )
		return;

	int32_t split = size < AV1_BLOCK_8X8 ? AV1_SPLIT_NONE : av1_part_read ( of, tile, row, col, size );
	int32_t part = av1_subsize [ split ] [ size ];
	int32_t small = av1_subsize [ AV1_SPLIT_FOUR ] [ size ];
	int32_t half = av1_wide_4 [ size ] >> 1;
	int32_t quarter = half >> 1;

	if ( part == AV1_NO_BLOCK || av1_plane_size [ part ] [ of.sequence.across ] [ of.sequence.down ] == AV1_NO_BLOCK ) {

		tile.problem = "a part of an AV1 frame has a shape that its colors do not allow";
		return;

	}

	switch ( split ) {

		case AV1_SPLIT_NONE:
			av1_block_run ( of, tile, row, col, part );
			break;

		case AV1_SPLIT_ACROSS:
			av1_block_run ( of, tile, row, col, part );

			if ( row + half < head.rows )
				av1_block_run ( of, tile, row + half, col, part );

			break;

		case AV1_SPLIT_DOWN:
			av1_block_run ( of, tile, row, col, part );

			if ( col + half < head.cols )
				av1_block_run ( of, tile, row, col + half, part );

			break;

		case AV1_SPLIT_FOUR:
			av1_part ( of, tile, row, col, part );
			av1_part ( of, tile, row, col + half, part );
			av1_part ( of, tile, row + half, col, part );
			av1_part ( of, tile, row + half, col + half, part );
			break;

		case 4:
			av1_block_run ( of, tile, row, col, small );
			av1_block_run ( of, tile, row, col + half, small );
			av1_block_run ( of, tile, row + half, col, part );
			break;

		case 5:
			av1_block_run ( of, tile, row, col, part );
			av1_block_run ( of, tile, row + half, col, small );
			av1_block_run ( of, tile, row + half, col + half, small );
			break;

		case 6:
			av1_block_run ( of, tile, row, col, small );
			av1_block_run ( of, tile, row + half, col, small );
			av1_block_run ( of, tile, row, col + half, part );
			break;

		case 7:
			av1_block_run ( of, tile, row, col, part );
			av1_block_run ( of, tile, row, col + half, small );
			av1_block_run ( of, tile, row + half, col + half, small );
			break;

		case 8:
			for ( int32_t i = 0; i < 4 && row + quarter * i < head.rows; i++ )
				av1_block_run ( of, tile, row + quarter * i, col, part );

			break;

		default:
			for ( int32_t i = 0; i < 4 && col + quarter * i < head.cols; i++ )
				av1_block_run ( of, tile, row, col + quarter * i, part );

			break;

	}

}

void films::av1_block_run ( av1_decoder& of, av1_tile& tile, int32_t row, int32_t col, int32_t size ) {

	const av1_sequence& all = of.sequence;
	av1_block& now = of.blocks.data ( ) [ static_cast < int64_t > ( row ) * of.head.cols + col ];

	if ( tile.problem )
		return;

	now = av1_block { };
	now.row = static_cast < int16_t > ( row );
	now.col = static_cast < int16_t > ( col );
	now.size = static_cast < uint8_t > ( size );
	tile.now = &now;
	tile.row = row;
	tile.col = col;
	tile.wide = av1_wide_4 [ size ];
	tile.high = av1_high_4 [ size ];
	tile.above = row > tile.row_start ? av1_block_at ( of, row - 1, col ) : nullptr;
	tile.left = col > tile.col_start ? av1_block_at ( of, row, col - 1 ) : nullptr;

	bool thin = all.across && tile.wide == 1;
	bool flat = all.down && tile.high == 1;

	tile.has_color = !all.gray && !( thin && ( col & 1 ) == 0 ) && !( flat && ( row & 1 ) == 0 );
	tile.above_color = tile.has_color && row - ( flat ? 1 : 0 ) > tile.row_start;
	tile.left_color = tile.has_color && col - ( thin ? 1 : 0 ) > tile.col_start;
	tile.copied = false;
	tile.filled = -1;
	tile.motion = av1_motion::PLAIN;
	tile.blend = av1_blend::EVEN;
	tile.blend_mode = -1;
	tile.warp_good = false;
	tile.leaf_count = 0;

	if ( of.head.intra )
		av1_choose_key ( of, tile );
	else
		av1_choose ( of, tile );

	av1_quants_set ( of, tile );
	av1_palette_map ( of, tile );
	av1_sizes_read ( of, tile );

	if ( now.skip )
		av1_levels_clear ( of, tile );

	av1_block_keep ( of, tile );

	if ( tile.problem )
		return;

	if ( now.inter )
		av1_move_block ( of, tile );

	av1_place_block ( of, tile );

}

void films::av1_block_keep ( av1_decoder& of, av1_tile& tile ) {

	const av1_head& head = of.head;
	const av1_block& now = *tile.now;
	int32_t cols = stock::min ( tile.wide, head.cols - tile.col );
	int32_t rows = stock::min ( tile.high, head.rows - tile.row );
	int32_t at = tile.row * head.cols + tile.col;
	uint8_t* segments = of.frames [ of.now ].segments.data ( );

	for ( int32_t y = 0; y < rows; y++ ) {

		int32_t* line = of.grid.data ( ) + at + y * head.cols;

		for ( int32_t x = 0; x < cols; x++ )
			line [ x ] = at;

		if ( head.segments )
			stock::bytes_fill ( segments + at + y * head.cols, now.segment, cols );

	}

	for ( int32_t k = 0; k < 2; k++ ) {

		if ( !now.colors [ k ] )
			continue;

		for ( int32_t x = 0; x < tile.wide; x++ )
			stock::bytes_copy ( tile.above_colors [ k ].data ( ) + ( tile.col + x ) * 8, tile.palette [ k ], 16 );

		for ( int32_t y = 0; y < tile.high; y++ )
			stock::bytes_copy ( tile.left_colors [ k ] [ ( tile.row + y ) & 31 ], tile.palette [ k ], 16 );

	}

}

void films::av1_levels_clear ( const av1_decoder& of, av1_tile& tile ) {

	for ( int32_t plane = 0; plane < ( tile.has_color ? 3 : 1 ); plane++ ) {

		int32_t across = plane ? of.sequence.across : 0;
		int32_t down = plane ? of.sequence.down : 0;
		int32_t left = tile.col >> across;
		int32_t top = ( tile.row & 31 ) >> down;
		int32_t wide = stock::max ( tile.wide >> across, 1 );
		int32_t high = stock::max ( tile.high >> down, 1 );

		stock::bytes_zero ( tile.above_levels [ plane ].data ( ) + left, wide );
		stock::bytes_zero ( tile.above_signs [ plane ].data ( ) + left, wide );
		stock::bytes_zero ( tile.left_levels [ plane ] + top, high );
		stock::bytes_zero ( tile.left_signs [ plane ] + top, high );

	}

}

void films::av1_skip_read ( const av1_decoder& of, av1_tile& tile ) {

	av1_block& now = *tile.now;

	if ( of.head.segment_first && av1_feature ( of, now.segment, AV1_FEATURE_SKIP ) )
		now.skip = true;
	else
		now.skip = av1_flag ( tile.bits, tile.chances.skip [ ( tile.above && tile.above->skip ? 1 : 0 ) + ( tile.left && tile.left->skip ? 1 : 0 ) ] );

}

int32_t films::av1_segment_read ( const av1_decoder& of, av1_tile& tile ) {

	const uint8_t* map = of.frames [ of.now ].segments.data ( ) + static_cast < int64_t > ( tile.row ) * of.head.cols + tile.col;
	int32_t corner = tile.above && tile.left ? map [ -of.head.cols - 1 ] : -1;
	int32_t above = tile.above ? map [ -of.head.cols ] : -1;
	int32_t left = tile.left ? map [ -1 ] : -1;
	int32_t near = above < 0 ? stock::max ( left, 0 ) : left < 0 ? above : corner == above ? above : left;

	if ( tile.now->skip )
		return near;

	int32_t context = 0;

	if ( corner >= 0 )
		context = corner == above && corner == left ? 2 : corner == above || corner == left || above == left ? 1 : 0;

	int32_t value = av1_take ( tile.bits, tile.chances.segment [ context ], 8 );
	int32_t most = of.head.segment_last + 1;

	if ( near > 0 && near >= most - 1 )
		value = most - value - 1;
	else if ( near > 0 && 2 * near < most ) {

		if ( value <= 2 * near )
			value = value & 1 ? near + ( ( value + 1 ) >> 1 ) : near - ( value >> 1 );

	} else if ( near > 0 ) {

		if ( value <= 2 * ( most - near - 1 ) )
			value = value & 1 ? near + ( ( value + 1 ) >> 1 ) : near - ( value >> 1 );
		else
			value = most - ( value + 1 );

	}

	return stock::clamp ( value, 0, of.head.segment_last );

}

void films::av1_segment_set ( const av1_decoder& of, av1_tile& tile, bool early ) {

	const av1_head& head = of.head;
	av1_block& now = *tile.now;

	if ( !head.segments || ( early != head.segment_first && head.segment_map ) || ( !early && !head.segment_map ) )
		return;

	int32_t before = 0;

	if ( of.segments_before && ( !head.segment_map || head.segment_guess ) ) {

		int32_t cols = stock::min ( tile.wide, head.cols - tile.col );
		int32_t rows = stock::min ( tile.high, head.rows - tile.row );

		before = 7;

		for ( int32_t y = 0; y < rows; y++ )
			for ( int32_t x = 0; x < cols; x++ )
				before = stock::min < int32_t > ( before, of.segments_before [ static_cast < int64_t > ( tile.row + y ) * head.cols + tile.col + x ] );

	}

	if ( !head.segment_map ) {

		now.segment = static_cast < uint8_t > ( before );
		return;

	}

	bool same = false;

	if ( head.segment_guess && ( early || !now.skip ) )
		same = av1_flag ( tile.bits, tile.chances.segment_same [ tile.above_same.data ( ) [ tile.col ] + tile.left_same [ tile.row & 31 ] ] );

	now.segment = static_cast < uint8_t > ( same ? before : av1_segment_read ( of, tile ) );

	if ( head.segment_guess ) {

		stock::bytes_fill ( tile.above_same.data ( ) + tile.col, same ? 1 : 0, tile.wide );
		stock::bytes_fill ( tile.left_same + ( tile.row & 31 ), same ? 1 : 0, tile.high );

	}

}

void films::av1_dering_read ( av1_decoder& of, av1_tile& tile ) {

	if ( tile.now->skip || !of.head.dering )
		return;

	int32_t across = ( of.head.cols + 15 ) >> 4;
	int32_t down = ( of.head.rows + 15 ) >> 4;
	int32_t row = tile.row >> 4;
	int32_t col = tile.col >> 4;
	int8_t* all = of.derings.data ( );

	if ( all [ row * across + col ] >= 0 )
		return;

	int8_t value = static_cast < int8_t > ( av1_number ( tile.bits, of.head.dering_bits ) );

	for ( int32_t y = row; y < stock::min ( down, row + stock::max ( tile.high >> 4, 1 ) ); y++ )
		for ( int32_t x = col; x < stock::min ( across, col + stock::max ( tile.wide >> 4, 1 ) ); x++ )
			all [ y * across + x ] = value;

}

int32_t films::av1_step_read ( av1_tile& tile, uint16_t* chances ) {

	int32_t size = av1_take ( tile.bits, chances, 4 );

	if ( size == AV1_STEP_ESCAPE ) {

		int32_t width = av1_number ( tile.bits, 3 ) + 1;

		size = av1_number ( tile.bits, width ) + ( 1 << width ) + 1;

	}

	return size && av1_bit ( tile.bits ) ? -size : size;

}

void films::av1_steps_read ( const av1_decoder& of, av1_tile& tile ) {

	const av1_head& head = of.head;

	if ( !tile.steps_due || ( tile.now->skip && tile.now->size == ( of.sequence.large ? AV1_BLOCK_128X128 : AV1_BLOCK_64X64 ) ) ) {

		tile.steps_due = false;
		return;

	}

	int32_t step = av1_step_read ( tile, tile.chances.quant_step );

	tile.steps_due = false;

	if ( step )
		tile.quant = stock::clamp ( tile.quant + step * ( 1 << head.quant_step_shift ), 1, 255 );

	for ( int32_t i = 0; head.smooth_steps && i < ( !head.smooth_apart ? 1 : of.sequence.gray ? 2 : 4 ); i++ ) {

		int32_t change = av1_step_read ( tile, tile.chances.smooth_step [ head.smooth_apart ? i + 1 : 0 ] );

		tile.smooth [ i ] = static_cast < int8_t > ( stock::clamp ( tile.smooth [ i ] + change * ( 1 << head.smooth_step_shift ), -AV1_SMOOTH_MOST, AV1_SMOOTH_MOST ) );

	}

}

void films::av1_quants_set ( const av1_decoder& of, av1_tile& tile ) {

	const av1_head& head = of.head;
	av1_block& now = *tile.now;
	int32_t base = av1_segment_quant ( of, now.segment, head.quant_steps ? tile.quant : head.quant );
	int32_t deep = ( of.sequence.depth - 8 ) >> 1;

	for ( int32_t i = 0; i < 3; i++ ) {

		tile.quants [ i ] [ 0 ] = av1_quant_dc [ deep ] [ stock::clamp ( base + head.quant_dc [ i ], 0, 255 ) ];
		tile.quants [ i ] [ 1 ] = av1_quant_ac [ deep ] [ stock::clamp ( base + head.quant_ac [ i ], 0, 255 ) ];

	}

	for ( int32_t i = 0; i < 4; i++ )
		now.smooth [ i ] = tile.smooth [ i ];

}

void films::av1_sizes_keep ( av1_tile& tile, int32_t row, int32_t col, int32_t wide, int32_t high, int32_t across, int32_t down ) {

	stock::bytes_fill ( tile.above_sizes.data ( ) + col, static_cast < uint8_t > ( across ), wide );
	stock::bytes_fill ( tile.left_sizes + ( row & 31 ), static_cast < uint8_t > ( down ), high );

}

void films::av1_sizes_read ( const av1_decoder& of, av1_tile& tile ) {

	const av1_block& now = *tile.now;
	int32_t whole = av1_tx_whole [ now.size ];
	int32_t wide = 1 << av1_tx_wide_log [ whole ];
	int32_t high = 1 << av1_tx_high_log [ whole ];
	bool picked = of.head.sizes_picked && now.size != AV1_BLOCK_4X4 && !tile.lossless;

	tile.tx = tile.lossless ? AV1_TX_4X4 : whole;

	if ( picked && now.inter && !now.skip ) {

		for ( int32_t row = 0; row < tile.high; row += high >> 2 )
			for ( int32_t col = 0; col < tile.wide; col += wide >> 2 )
				av1_sizes_split ( of, tile, tile.row + row, tile.col + col, whole, 0 );

		return;

	}

	if ( picked && !now.inter ) {

		int32_t above = !tile.above ? 0 : tile.above->inter ? av1_wide_4 [ tile.above->size ] * 4 : tile.above_sizes.data ( ) [ tile.col ];
		int32_t left = !tile.left ? 0 : tile.left->inter ? av1_high_4 [ tile.left->size ] * 4 : tile.left_sizes [ tile.row & 31 ];
		int32_t near = ( above >= wide ? 1 : 0 ) + ( left >= high ? 1 : 0 );
		int32_t depth = av1_tx_depths [ now.size ];
		int32_t count = depth > 1 ? av1_take ( tile.bits, tile.chances.size_more [ depth - 2 ] [ near ], 3 ) : av1_take ( tile.bits, tile.chances.size_8 [ near ], 2 );

		for ( int32_t i = 0; i < count; i++ )
			tile.tx = av1_tx_halves [ tile.tx ];

	}

	if ( now.inter && now.skip )
		av1_sizes_keep ( tile, tile.row, tile.col, tile.wide, tile.high, tile.wide * 4, tile.high * 4 );
	else
		av1_sizes_keep ( tile, tile.row, tile.col, tile.wide, tile.high, 1 << av1_tx_wide_log [ tile.tx ], 1 << av1_tx_high_log [ tile.tx ] );

}

void films::av1_sizes_split ( const av1_decoder& of, av1_tile& tile, int32_t row, int32_t col, int32_t tx, int32_t depth ) {

	if ( row >= of.head.rows || col >= of.head.cols )
		return;

	int32_t wide = 1 << av1_tx_wide_log [ tx ];
	int32_t high = 1 << av1_tx_high_log [ tx ];
	bool split = false;

	if ( tx != AV1_TX_4X4 && depth < AV1_LEAF_DEPTH ) {

		int32_t near = ( tile.above_sizes.data ( ) [ col ] < wide ? 1 : 0 ) + ( tile.left_sizes [ row & 31 ] < high ? 1 : 0 );
		int32_t most = stock::min < int32_t > ( stock::max ( av1_wide_log [ tile.now->size ], av1_high_log [ tile.now->size ] ), AV1_TX_64X64 );

		split = av1_flag ( tile.bits, tile.chances.size_split [ ( av1_tx_large [ tx ] != most ? 3 : 0 ) + ( AV1_TX_64X64 - most ) * 6 + near ] );

	}

	if ( !split ) {

		tile.leaves [ tile.leaf_count++ ] = static_cast < uint8_t > ( tx );
		av1_sizes_keep ( tile, row, col, wide >> 2, high >> 2, wide, high );
		return;

	}

	int32_t small = av1_tx_halves [ tx ];
	int32_t across = 1 << ( av1_tx_wide_log [ small ] - 2 );
	int32_t down = 1 << ( av1_tx_high_log [ small ] - 2 );

	for ( int32_t y = 0; y < high >> 2; y += down )
		for ( int32_t x = 0; x < wide >> 2; x += across )
			av1_sizes_split ( of, tile, row + y, col + x, small, depth + 1 );

}