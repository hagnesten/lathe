#include "films/av1/placing/placing.h"
#include "films/av1/residue/residue.h"
#include "films/av1/tables/shapes/shapes.h"
#include "films/av1/turning/turning.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

int32_t films::av1_color_tx ( const av1_decoder& of, const av1_tile& tile ) {

	if ( tile.lossless )
		return AV1_TX_4X4;

	int32_t tx = av1_tx_whole [ av1_plane_size [ tile.now->size ] [ of.sequence.across ] [ of.sequence.down ] ];

	if ( av1_tx_large [ tx ] != AV1_TX_64X64 )
		return tx;

	return tx == AV1_TX_16X64 ? AV1_TX_16X32 : tx == AV1_TX_64X16 ? AV1_TX_32X16 : AV1_TX_32X32;

}

films::av1_guess_place films::av1_guess_at ( const av1_decoder& of, const av1_tile& tile, int32_t plane, int32_t x, int32_t y, int32_t wide_log, int32_t high_log ) {

	int32_t across = plane ? of.sequence.across : 0;
	int32_t down = plane ? of.sequence.down : 0;
	int32_t mask = of.sequence.large ? 31 : 15;
	int32_t row = ( y >> 2 ) & ( mask >> down );
	int32_t col = ( x >> 2 ) & ( mask >> across );
	const uint64_t* done = tile.done [ plane ];
	av1_guess_place at;

	at.plane = plane;
	at.x = x;
	at.y = y;
	at.wide_log = wide_log;
	at.high_log = high_log;
	at.left = plane ? tile.left_color : tile.left != nullptr;
	at.above = plane ? tile.above_color : tile.above != nullptr;
	at.more_right = ( done [ row ] >> ( col + ( 1 << ( wide_log - 2 ) ) + 1 ) ) & 1;
	at.more_down = ( done [ row + ( 1 << ( high_log - 2 ) ) + 1 ] >> col ) & 1;
	at.depth = of.sequence.depth;
	at.last_x = ( ( of.head.cols * 4 ) >> across ) - 1;
	at.last_y = ( ( of.head.rows * 4 ) >> down ) - 1;

	return at;

}

void films::av1_place_block ( av1_decoder& of, av1_tile& tile ) {

	bool inter = tile.now->inter;
	int32_t color_tx = tile.has_color ? av1_color_tx ( of, tile ) : 0;
	int32_t leaf = 0;

	for ( int32_t chunk_y = 0; chunk_y < tile.high; chunk_y += 16 )
		for ( int32_t chunk_x = 0; chunk_x < tile.wide; chunk_x += 16 )
			for ( int32_t plane = 0; plane < ( tile.has_color ? 3 : 1 ); plane++ ) {

				int32_t across = plane ? of.sequence.across : 0;
				int32_t down = plane ? of.sequence.down : 0;
				int32_t left = ( ( tile.col >> across ) + ( chunk_x >> across ) ) * 4;
				int32_t top = ( ( tile.row >> down ) + ( chunk_y >> down ) ) * 4;
				int32_t wide = stock::max ( stock::min ( tile.wide, 16 ) >> across, 1 ) * 4;
				int32_t high = stock::max ( stock::min ( tile.high, 16 ) >> down, 1 ) * 4;
				int32_t tx = plane ? color_tx : tile.tx;

				if ( inter && !plane && tile.leaf_count > 0 ) {

					av1_place_leaves ( of, tile, leaf, left, top, wide, high );
					continue;

				}

				for ( int32_t y = 0; y < high; y += 1 << av1_tx_high_log [ tx ] )
					for ( int32_t x = 0; x < wide; x += 1 << av1_tx_wide_log [ tx ] )
						av1_place ( of, tile, plane, tx, left + x, top + y );

			}

}

void films::av1_place_leaves ( av1_decoder& of, av1_tile& tile, int32_t& leaf, int32_t x, int32_t y, int32_t wide, int32_t high ) {

	if ( x >= of.head.cols * 4 || y >= of.head.rows * 4 || leaf >= tile.leaf_count )
		return;

	int32_t tx = tile.leaves [ leaf ];

	if ( wide <= 1 << av1_tx_wide_log [ tx ] && high <= 1 << av1_tx_high_log [ tx ] ) {

		leaf++;
		av1_place ( of, tile, 0, tx, x, y );
		return;

	}

	int32_t step_x = wide >= high ? wide / 2 : wide;
	int32_t step_y = high >= wide ? high / 2 : high;

	for ( int32_t row = 0; row < high; row += step_y )
		for ( int32_t col = 0; col < wide; col += step_x )
			av1_place_leaves ( of, tile, leaf, x + col, y + row, step_x, step_y );

}

void films::av1_place_still ( av1_decoder& of, av1_tile& tile, int32_t plane, int32_t tx, int32_t x, int32_t y ) {

	const av1_block& now = *tile.now;
	raw_picture& picture = of.frames [ of.now ].picture;
	int32_t across = plane ? of.sequence.across : 0;
	int32_t down = plane ? of.sequence.down : 0;
	int64_t stride = picture.strides [ plane ];
	uint16_t* to = picture.planes [ plane ].data ( ) + y * stride + x;
	int32_t wide = 1 << av1_tx_wide_log [ tx ];
	int32_t high = 1 << av1_tx_high_log [ tx ];
	int32_t in_x = x - ( tile.col >> across ) * 4;
	int32_t in_y = y - ( tile.row >> down ) * 4;

	if ( now.colors [ plane ? 1 : 0 ] ) {

		const uint16_t* colors = tile.palette [ plane ];
		const uint8_t* map = tile.palette_map [ plane ? 1 : 0 ] + in_y * 64 + in_x;

		for ( int32_t row = 0; row < high; row++ )
			for ( int32_t col = 0; col < wide; col++ )
				to [ row * stride + col ] = colors [ map [ row * 64 + col ] ];

	} else {

		av1_guess_place at = av1_guess_at ( of, tile, plane, x, y, av1_tx_wide_log [ tx ], av1_tx_high_log [ tx ] );
		bool shared = plane && now.color_mode == AV1_MODE_SHARED;

		at.to = to;
		at.stride = stride;
		at.left = at.left || in_x > 0;
		at.above = at.above || in_y > 0;
		at.mode = !plane ? now.mode : shared ? AV1_MODE_FLAT : now.color_mode;
		av1_guess ( of, tile, at );

		if ( shared )
			av1_guess_shared ( of, tile, at );

	}

	if ( !plane ) {

		tile.luma_right = x + wide;
		tile.luma_bottom = y + high;

	}

}

void films::av1_place ( av1_decoder& of, av1_tile& tile, int32_t plane, int32_t tx, int32_t x, int32_t y ) {

	const av1_head& head = of.head;
	int32_t across = plane ? of.sequence.across : 0;
	int32_t down = plane ? of.sequence.down : 0;
	int32_t cols = head.cols >> across;
	int32_t rows = head.rows >> down;
	int32_t col = x >> 2;
	int32_t row = y >> 2;
	int32_t wide = 1 << ( av1_tx_wide_log [ tx ] - 2 );
	int32_t high = 1 << ( av1_tx_high_log [ tx ] - 2 );

	if ( col >= cols || row >= rows || tile.problem )
		return;

	if ( !tile.now->inter )
		av1_place_still ( of, tile, plane, tx, x, y );

	if ( !tile.now->skip ) {

		int32_t type = AV1_TYPE_DCT;

		if ( av1_levels_read ( of, tile, plane, tx, col, row, type ) > 0 ) {

			raw_picture& picture = of.frames [ of.now ].picture;
			int64_t stride = picture.strides [ plane ];

			av1_turn ( tile, tx, type, picture.planes [ plane ].data ( ) + y * stride + x, stride, of.sequence.depth );

		}

	}

	int32_t mask = of.sequence.large ? 31 : 15;
	int32_t near_row = row & ( mask >> down );
	uint64_t bits = ( ( static_cast < uint64_t > ( 1 ) << wide ) - 1 ) << ( ( col & ( mask >> across ) ) + 1 );

	for ( int32_t i = 0; i < high; i++ )
		tile.done [ plane ] [ near_row + i + 1 ] |= bits;

	if ( plane == 2 )
		return;

	uint8_t* sizes = of.sizes [ plane ].data ( ) + static_cast < int64_t > ( row ) * head.cols + col;

	for ( int32_t i = 0; i < stock::min ( high, rows - row ); i++ )
		stock::bytes_fill ( sizes + static_cast < int64_t > ( i ) * head.cols, static_cast < uint8_t > ( tx ), stock::min ( wide, cols - col ) );

}