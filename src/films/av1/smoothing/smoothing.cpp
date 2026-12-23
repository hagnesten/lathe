#include "films/av1/smoothing/smoothing.h"
#include "films/av1/tables/shapes/shapes.h"
#include "jobs/loops/loops.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void films::av1_smooth_frame ( av1_decoder& of, jobs::pool& on ) {

	const av1_head& head = of.head;

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		int32_t bands = ( ( pass ? head.cols : head.rows ) + AV1_SMOOTH_BAND - 1 ) / AV1_SMOOTH_BAND;

		jobs::parallel_for ( on, bands, 1, [ & ] ( const jobs::piece& part ) {

			for ( int64_t i = part.begin; i < part.end; i++ )
				for ( int32_t plane = 0; plane < ( of.sequence.gray ? 1 : 3 ); plane++ )
					if ( plane == 0 || head.smooth [ plane + 1 ] )
						av1_smooth_band ( of, plane, pass, static_cast < int32_t > ( i ) );

		} );

	}

}

void films::av1_smooth_band ( av1_decoder& of, int32_t plane, int32_t pass, int32_t band ) {

	const av1_head& head = of.head;
	int32_t step_col = 1 << ( plane ? of.sequence.across : 0 );
	int32_t step_row = 1 << ( plane ? of.sequence.down : 0 );
	int32_t start = band * AV1_SMOOTH_BAND;
	int32_t rows = ( head.height + 3 ) >> 2;
	int32_t cols = ( head.width + 3 ) >> 2;
	int32_t row_end = pass ? rows : stock::min ( rows, start + AV1_SMOOTH_BAND );
	int32_t col_end = pass ? stock::min ( cols, start + AV1_SMOOTH_BAND ) : cols;

	for ( int32_t row = pass ? step_row : start; row < row_end; row += step_row )
		for ( int32_t col = pass ? start : step_col; col < col_end; col += step_col )
			av1_smooth_cell ( of, plane, pass, row, col );

}

void films::av1_smooth_cell ( av1_decoder& of, int32_t plane, int32_t pass, int32_t row, int32_t col ) {

	const av1_head& head = of.head;
	int32_t across = plane ? of.sequence.across : 0;
	int32_t down = plane ? of.sequence.down : 0;
	int32_t cell_x = col >> across;
	int32_t cell_y = row >> down;
	const uint8_t* sizes = of.sizes [ plane ? 1 : 0 ].data ( ) + static_cast < int64_t > ( cell_y ) * head.cols + cell_x;
	int32_t log = ( pass ? av1_tx_high_log : av1_tx_wide_log ) [ sizes [ 0 ] ];
	int32_t place = ( pass ? cell_y : cell_x ) * 4;

	if ( place & ( ( 1 << log ) - 1 ) )
		return;

	int32_t near_row = row | down;
	int32_t near_col = col | across;
	const av1_block* now = av1_block_at ( of, near_row, near_col );
	const av1_block* before = av1_block_at ( of, near_row - ( pass ? 1 << down : 0 ), near_col - ( pass ? 0 : 1 << across ) );

	if ( !now || !before )
		return;

	int32_t size = av1_plane_size [ now->size ] [ across ] [ down ];
	int32_t side = 4 << ( pass ? av1_high_log : av1_wide_log ) [ size ];

	if ( ( place & ( side - 1 ) ) && now->skip && now->refs [ 0 ] > 0 )
		return;

	int32_t which = plane ? plane + 1 : pass;
	int32_t level = av1_smooth_level ( of, *now, which );

	if ( level == 0 )
		level = av1_smooth_level ( of, *before, which );

	if ( level == 0 )
		return;

	raw_picture& picture = of.frames [ of.now ].picture;
	int64_t stride = picture.strides [ plane ];
	int32_t other = ( pass ? av1_tx_high_log : av1_tx_wide_log ) [ sizes [ pass ? -head.cols : -1 ] ];
	int32_t least = stock::min ( stock::min ( log, other ), 4 );
	int32_t shift = head.sharp > 4 ? 2 : head.sharp > 0 ? 1 : 0;
	int32_t near = head.sharp > 0 ? stock::clamp ( level >> shift, 1, 9 - head.sharp ) : stock::max ( 1, level >> shift );
	int32_t up = of.sequence.depth - 8;
	av1_edge by;

	by.at = picture.planes [ plane ].data ( ) + cell_y * 4 * stride + cell_x * 4;
	by.across = pass ? stride : 1;
	by.along = pass ? 1 : stride;
	by.taps = least == 2 ? 4 : plane ? 6 : least == 3 ? 8 : 16;
	by.limit = near << up;
	by.step = ( 2 * ( level + 2 ) + near ) << up;
	by.rough = ( level >> 4 ) << up;
	by.flat = 1 << up;
	by.depth = of.sequence.depth;
	av1_smooth_edge ( by );

}

int32_t films::av1_smooth_level ( const av1_decoder& of, const av1_block& block, int32_t which ) {

	const av1_head& head = of.head;
	const av1_kept& kept = of.kept;
	int32_t ref = stock::max < int32_t > ( block.refs [ 0 ], 0 );
	int32_t level = stock::clamp ( block.smooth [ head.smooth_apart ? which : 0 ] + head.smooth [ which ], 0, AV1_SMOOTH_TOP );

	if ( av1_feature ( of, block.segment, AV1_FEATURE_SMOOTH + which ) )
		level = stock::clamp ( level + kept.values [ block.segment ] [ AV1_FEATURE_SMOOTH + which ], 0, AV1_SMOOTH_TOP );

	if ( !head.shifted )
		return level;

	int32_t scale = 1 << ( level >> 5 );
	bool moved = block.mode >= AV1_MODE_NEAREST && block.mode != AV1_MODE_GLOBAL && block.mode != AV1_MODE_GLOBAL_GLOBAL;

	level += kept.ref_shifts [ ref ] * scale;

	if ( ref > 0 )
		level += kept.mode_shifts [ moved ? 1 : 0 ] * scale;

	return stock::clamp ( level, 0, AV1_SMOOTH_TOP );

}

void films::av1_smooth_narrow ( uint16_t* at, int64_t across, bool rough, int32_t depth ) {

	const int32_t low = -( 1 << ( depth - 1 ) );
	const int32_t high = ( 1 << ( depth - 1 ) ) - 1;
	int32_t p1 = at [ -2 * across ] + low;
	int32_t p0 = at [ -across ] + low;
	int32_t q0 = at [ 0 ] + low;
	int32_t q1 = at [ across ] + low;
	int32_t change = stock::clamp ( ( rough ? stock::clamp ( p1 - q1, low, high ) : 0 ) + 3 * ( q0 - p0 ), low, high );
	int32_t one = stock::min ( change + 4, high ) >> 3;
	int32_t two = stock::min ( change + 3, high ) >> 3;

	at [ 0 ] = static_cast < uint16_t > ( stock::clamp ( q0 - one, low, high ) - low );
	at [ -across ] = static_cast < uint16_t > ( stock::clamp ( p0 + two, low, high ) - low );

	if ( rough )
		return;

	int32_t half = ( one + 1 ) >> 1;

	at [ across ] = static_cast < uint16_t > ( stock::clamp ( q1 - half, low, high ) - low );
	at [ -2 * across ] = static_cast < uint16_t > ( stock::clamp ( p1 + half, low, high ) - low );

}

void films::av1_smooth_wide ( uint16_t* at, int64_t across, int32_t reach ) {

	int32_t before [ AV1_SMOOTH_ROOM ] = { };
	int32_t count = ( reach + 1 ) * 2;
	int32_t log = reach == 6 ? 4 : 3;
	int32_t twice = reach == 3 ? 0 : 1;

	for ( int32_t i = 0; i < count; i++ )
		before [ i ] = at [ ( i - reach - 1 ) * across ];

	for ( int32_t i = 1; i < count - 1; i++ ) {

		int32_t sum = 1 << ( log - 1 );

		for ( int32_t j = -reach; j <= reach; j++ )
			sum += before [ stock::clamp ( i + j, 0, count - 1 ) ] << ( j >= -twice && j <= twice ? 1 : 0 );

		at [ ( i - reach - 1 ) * across ] = static_cast < uint16_t > ( sum >> log );

	}

}

void films::av1_smooth_edge ( const av1_edge& by ) {

	const int64_t across = by.across;

	for ( int32_t i = 0; i < 4; i++ ) {

		uint16_t* at = by.at + i * by.along;
		int32_t p1 = at [ -2 * across ];
		int32_t p0 = at [ -across ];
		int32_t q0 = at [ 0 ];
		int32_t q1 = at [ across ];
		int32_t near_p = stock::abs ( p1 - p0 );
		int32_t near_q = stock::abs ( q1 - q0 );
		bool flat = by.taps >= 6 && near_p <= by.flat && near_q <= by.flat;

		if ( near_p > by.limit || near_q > by.limit || stock::abs ( p0 - q0 ) * 2 + stock::abs ( p1 - q1 ) / 2 > by.step )
			continue;

		if ( by.taps >= 6 ) {

			int32_t p2 = at [ -3 * across ];
			int32_t q2 = at [ 2 * across ];

			if ( stock::abs ( p2 - p1 ) > by.limit || stock::abs ( q2 - q1 ) > by.limit )
				continue;

			flat = flat && stock::abs ( p2 - p0 ) <= by.flat && stock::abs ( q2 - q0 ) <= by.flat;

			if ( by.taps >= 8 ) {

				int32_t p3 = at [ -4 * across ];
				int32_t q3 = at [ 3 * across ];

				if ( stock::abs ( p3 - p2 ) > by.limit || stock::abs ( q3 - q2 ) > by.limit )
					continue;

				flat = flat && stock::abs ( p3 - p0 ) <= by.flat && stock::abs ( q3 - q0 ) <= by.flat;

			}

		}

		if ( !flat ) {

			av1_smooth_narrow ( at, across, near_p > by.rough || near_q > by.rough, by.depth );
			continue;

		}

		bool whole = by.taps == 16;

		for ( int32_t k = 4; whole && k < 7; k++ )
			whole = stock::abs ( at [ k * across ] - q0 ) <= by.flat && stock::abs ( at [ ( -1 - k ) * across ] - p0 ) <= by.flat;

		av1_smooth_wide ( at, across, whole ? 6 : by.taps == 6 ? 2 : 3 );

	}

}