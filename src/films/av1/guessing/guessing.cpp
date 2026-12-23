#include "films/av1/guessing/guessing.h"
#include "films/av1/tables/filters/filters.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

void films::av1_guess ( const av1_decoder& of, av1_tile& tile, const av1_guess_place& at ) {

	uint16_t* above = tile.edge_above + AV1_EDGE_START;
	uint16_t* left = tile.edge_left + AV1_EDGE_START;

	av1_edges_read ( tile, at );

	if ( at.plane == 0 && tile.filled >= 0 )
		av1_guess_filled ( at, above, left, tile.filled );
	else if ( at.mode == AV1_MODE_FLAT )
		av1_guess_flat ( at, above, left );
	else if ( at.mode <= AV1_MODE_TILTED )
		av1_guess_tilted ( of, tile, at, above, left );
	else if ( at.mode == AV1_MODE_PAETH )
		av1_guess_paeth ( at, above, left );
	else
		av1_guess_smooth ( at, above, left );

}

void films::av1_edges_read ( av1_tile& tile, const av1_guess_place& at ) {

	uint16_t* above = tile.edge_above + AV1_EDGE_START;
	uint16_t* left = tile.edge_left + AV1_EDGE_START;
	int32_t wide = 1 << at.wide_log;
	int32_t high = 1 << at.high_log;
	int32_t count = wide + high;
	const uint16_t* up = at.to - at.stride;
	const uint16_t* back = at.to - 1;
	int32_t middle = 1 << ( at.depth - 1 );

	if ( at.above ) {

		int32_t most = stock::min ( at.last_x - at.x, ( at.more_right ? 2 * wide : wide ) - 1 );
		int32_t copied = stock::min ( most + 1, count );

		stock::bytes_copy ( above, up, copied * 2 );

		for ( int32_t i = copied; i < count; i++ )
			above [ i ] = up [ most ];

	} else {

		uint16_t value = static_cast < uint16_t > ( at.left ? back [ 0 ] : middle - 1 );

		for ( int32_t i = 0; i < count; i++ )
			above [ i ] = value;

	}

	if ( at.left ) {

		int32_t most = stock::min ( at.last_y - at.y, ( at.more_down ? 2 * high : high ) - 1 );

		for ( int32_t i = 0; i < count; i++ )
			left [ i ] = back [ stock::min ( i, most ) * at.stride ];

	} else {

		uint16_t value = static_cast < uint16_t > ( at.above ? up [ 0 ] : middle + 1 );

		for ( int32_t i = 0; i < count; i++ )
			left [ i ] = value;

	}

	above [ -1 ] = at.above ? up [ at.left ? -1 : 0 ] : static_cast < uint16_t > ( at.left ? back [ 0 ] : middle );
	left [ -1 ] = above [ -1 ];

}

void films::av1_guess_flat ( const av1_guess_place& at, const uint16_t* above, const uint16_t* left ) {

	int32_t wide = 1 << at.wide_log;
	int32_t high = 1 << at.high_log;
	int32_t sum = 0;
	int32_t count = 0;

	for ( int32_t i = 0; at.above && i < wide; i++ )
		sum += above [ i ];

	for ( int32_t i = 0; at.left && i < high; i++ )
		sum += left [ i ];

	count = ( at.above ? wide : 0 ) + ( at.left ? high : 0 );

	uint16_t value = static_cast < uint16_t > ( count ? ( sum + ( count >> 1 ) ) / count : 1 << ( at.depth - 1 ) );

	for ( int32_t y = 0; y < high; y++ )
		for ( int32_t x = 0; x < wide; x++ )
			at.to [ y * at.stride + x ] = value;

}

void films::av1_guess_paeth ( const av1_guess_place& at, const uint16_t* above, const uint16_t* left ) {

	int32_t corner = above [ -1 ];

	for ( int32_t y = 0; y < 1 << at.high_log; y++ )
		for ( int32_t x = 0; x < 1 << at.wide_log; x++ ) {

			int32_t up = above [ x ];
			int32_t back = left [ y ];
			int32_t far_left = up < corner ? corner - up : up - corner;
			int32_t far_up = back < corner ? corner - back : back - corner;
			int32_t both = up + back - 2 * corner;
			int32_t far_corner = both < 0 ? -both : both;

			at.to [ y * at.stride + x ] = static_cast < uint16_t > ( far_left <= far_up && far_left <= far_corner ? back : far_up <= far_corner ? up : corner );

		}

}

void films::av1_guess_smooth ( const av1_guess_place& at, const uint16_t* above, const uint16_t* left ) {

	const uint8_t* fades [ 5 ] = { av1_fades_4, av1_fades_8, av1_fades_16, av1_fades_32, av1_fades_64 };
	const uint8_t* across = fades [ at.wide_log - 2 ];
	const uint8_t* down = fades [ at.high_log - 2 ];
	int32_t wide = 1 << at.wide_log;
	int32_t high = 1 << at.high_log;
	int32_t right = above [ wide - 1 ];
	int32_t bottom = left [ high - 1 ];

	for ( int32_t y = 0; y < high; y++ ) {

		uint16_t* __restrict to = at.to + y * at.stride;
		int32_t by = down [ y ];
		int32_t back = left [ y ];

		if ( at.mode == AV1_MODE_SMOOTH )
			for ( int32_t x = 0; x < wide; x++ )
				to [ x ] = static_cast < uint16_t > ( ( by * above [ x ] + ( 256 - by ) * bottom + across [ x ] * back + ( 256 - across [ x ] ) * right + 256 ) >> 9 );
		else if ( at.mode == AV1_MODE_SMOOTH_DOWN )
			for ( int32_t x = 0; x < wide; x++ )
				to [ x ] = static_cast < uint16_t > ( ( by * above [ x ] + ( 256 - by ) * bottom + 128 ) >> 8 );
		else
			for ( int32_t x = 0; x < wide; x++ )
				to [ x ] = static_cast < uint16_t > ( ( across [ x ] * back + ( 256 - across [ x ] ) * right + 128 ) >> 8 );

	}

}

void films::av1_guess_filled ( const av1_guess_place& at, const uint16_t* above, const uint16_t* left, int32_t kind ) {

	int32_t most = ( 1 << at.depth ) - 1;

	for ( int32_t y = 0; y < 1 << at.high_log; y += 2 )
		for ( int32_t x = 0; x < 1 << at.wide_log; x += 4 ) {

			uint16_t* to = at.to + y * at.stride + x;
			const uint16_t* up = y ? to - at.stride : above + x;
			int32_t near [ 7 ] = { };

			near [ 0 ] = y && x == 0 ? left [ y - 1 ] : up [ -1 ];
			near [ 5 ] = x ? to [ -1 ] : left [ y ];
			near [ 6 ] = x ? to [ at.stride - 1 ] : left [ y + 1 ];

			for ( int32_t i = 0; i < 4; i++ )
				near [ i + 1 ] = up [ i ];

			for ( int32_t i = 0; i < 8; i++ ) {

				int32_t sum = 0;

				for ( int32_t k = 0; k < 7; k++ )
					sum += av1_intra_taps [ kind ] [ i ] [ k ] * near [ k ];

				sum = sum < 0 ? -( ( 8 - sum ) >> 4 ) : ( sum + 8 ) >> 4;
				to [ ( i >> 2 ) * at.stride + ( i & 3 ) ] = static_cast < uint16_t > ( stock::clamp ( sum, 0, most ) );

			}

		}

}

bool films::av1_smooth_at ( const av1_decoder& of, int32_t row, int32_t col, int32_t plane ) {

	const av1_block* from = av1_block_at ( of, stock::min ( row, of.head.rows - 1 ), stock::min ( col, of.head.cols - 1 ) );

	if ( !from || ( plane && from->refs [ 0 ] > 0 ) )
		return false;

	int32_t mode = plane ? from->color_mode : from->mode;

	return mode >= AV1_MODE_SMOOTH && mode <= AV1_MODE_SMOOTH_ACROSS;

}

bool films::av1_near_smooth ( const av1_decoder& of, const av1_tile& tile, int32_t plane ) {

	int32_t across = plane ? of.sequence.across : 0;
	int32_t down = plane ? of.sequence.down : 0;

	if ( plane ? tile.above_color : tile.above != nullptr )
		if ( av1_smooth_at ( of, tile.row - 1 - ( down && ( tile.row & 1 ) ? 1 : 0 ), tile.col + ( across && !( tile.col & 1 ) ? 1 : 0 ), plane ) )
			return true;

	if ( plane ? tile.left_color : tile.left != nullptr )
		return av1_smooth_at ( of, tile.row + ( down && !( tile.row & 1 ) ? 1 : 0 ), tile.col - 1 - ( across && ( tile.col & 1 ) ? 1 : 0 ), plane );

	return false;

}

int32_t films::av1_edge_strength ( int32_t sides, bool smooth, int32_t turn ) {

	int32_t far = turn < 0 ? -turn : turn;

	if ( smooth ) {

		if ( sides <= 8 )
			return far >= 64 ? 2 : far >= 40 ? 1 : 0;

		if ( sides <= 16 )
			return far >= 48 ? 2 : far >= 20 ? 1 : 0;

		return sides > 24 || far >= 4 ? 3 : 0;

	}

	if ( sides <= 8 )
		return far >= 56 ? 1 : 0;

	if ( sides <= 16 )
		return far >= 40 ? 1 : 0;

	if ( sides <= 24 )
		return far >= 32 ? 3 : far >= 16 ? 2 : far >= 8 ? 1 : 0;

	if ( sides <= 32 )
		return far >= 32 ? 3 : far >= 4 ? 2 : 1;

	return 3;

}

bool films::av1_edge_doubles ( int32_t sides, bool smooth, int32_t turn ) {

	int32_t far = turn < 0 ? -turn : turn;

	return far > 0 && far < 40 && sides <= ( smooth ? 8 : 16 );

}

void films::av1_edge_filter ( uint16_t* edge, int32_t count, int32_t strength ) {

	const uint8_t taps [ 3 ] [ 5 ] = { { 0, 4, 8, 4, 0 }, { 0, 5, 6, 5, 0 }, { 2, 4, 4, 4, 2 } };
	uint16_t before [ 132 ] = { };

	if ( strength == 0 )
		return;

	stock::bytes_copy ( before, edge - 1, count * 2 );

	for ( int32_t i = 1; i < count; i++ ) {

		int32_t sum = 0;

		for ( int32_t k = 0; k < 5; k++ )
			sum += taps [ strength - 1 ] [ k ] * before [ stock::clamp ( i - 2 + k, 0, count - 1 ) ];

		edge [ i - 1 ] = static_cast < uint16_t > ( ( sum + 8 ) >> 4 );

	}

}

void films::av1_edge_double ( uint16_t* edge, int32_t count, int32_t most ) {

	int32_t before [ 36 ] = { };

	before [ 0 ] = edge [ -1 ];
	before [ count + 2 ] = edge [ count - 1 ];

	for ( int32_t i = -1; i < count; i++ )
		before [ i + 2 ] = edge [ i ];

	edge [ -2 ] = static_cast < uint16_t > ( before [ 0 ] );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t sum = 9 * ( before [ i + 1 ] + before [ i + 2 ] ) - before [ i ] - before [ i + 3 ];

		edge [ 2 * i - 1 ] = static_cast < uint16_t > ( stock::clamp ( ( sum + 8 ) >> 4, 0, most ) );
		edge [ 2 * i ] = static_cast < uint16_t > ( before [ i + 2 ] );

	}

}

void films::av1_guess_tilted ( const av1_decoder& of, const av1_tile& tile, const av1_guess_place& at, uint16_t* above, uint16_t* left ) {

	int32_t wide = 1 << at.wide_log;
	int32_t high = 1 << at.high_log;
	int32_t most = ( 1 << at.depth ) - 1;
	int32_t angle = av1_angles [ at.mode ] + tile.tilt [ at.plane ? 1 : 0 ] * 3;
	int32_t twice_above = 0;
	int32_t twice_left = 0;

	if ( angle == 90 ) {

		for ( int32_t y = 0; y < high; y++ )
			stock::bytes_copy ( at.to + y * at.stride, above, wide * 2 );

		return;

	}

	if ( angle == 180 ) {

		for ( int32_t y = 0; y < high; y++ )
			for ( int32_t x = 0; x < wide; x++ )
				at.to [ y * at.stride + x ] = left [ y ];

		return;

	}

	if ( of.sequence.edges ) {

		bool smooth = av1_near_smooth ( of, tile, at.plane );

		if ( angle > 90 && angle < 180 && wide + high >= 24 ) {

			above [ -1 ] = static_cast < uint16_t > ( ( left [ 0 ] * 5 + above [ -1 ] * 6 + above [ 0 ] * 5 + 8 ) >> 4 );
			left [ -1 ] = above [ -1 ];

		}

		if ( at.above )
			av1_edge_filter ( above, stock::min ( wide, at.last_x - at.x + 1 ) + ( angle < 90 ? high : 0 ) + 1, av1_edge_strength ( wide + high, smooth, angle - 90 ) );

		if ( at.left )
			av1_edge_filter ( left, stock::min ( high, at.last_y - at.y + 1 ) + ( angle > 180 ? wide : 0 ) + 1, av1_edge_strength ( wide + high, smooth, angle - 180 ) );

		if ( av1_edge_doubles ( wide + high, smooth, angle - 90 ) ) {

			twice_above = 1;
			av1_edge_double ( above, wide + ( angle < 90 ? high : 0 ), most );

		}

		if ( av1_edge_doubles ( wide + high, smooth, angle - 180 ) ) {

			twice_left = 1;
			av1_edge_double ( left, high + ( angle > 180 ? wide : 0 ), most );

		}

	}

	if ( angle < 90 )
		av1_guess_rising ( at, above, av1_slopes [ angle ], twice_above );
	else if ( angle > 180 )
		av1_guess_falling ( at, left, av1_slopes [ 270 - angle ], twice_left );
	else
		av1_guess_between ( at, above, left, av1_slopes [ 180 - angle ], av1_slopes [ angle - 90 ], twice_above, twice_left );

}

void films::av1_guess_rising ( const av1_guess_place& at, const uint16_t* above, int32_t step, int32_t twice ) {

	int32_t wide = 1 << at.wide_log;
	int32_t high = 1 << at.high_log;
	int32_t most = ( wide + high - 1 ) << twice;

	for ( int32_t y = 0; y < high; y++ ) {

		uint16_t* to = at.to + y * at.stride;
		int32_t place = ( y + 1 ) * step;
		int32_t first = place >> ( 6 - twice );
		int32_t part = ( ( place << twice ) >> 1 ) & 31;

		for ( int32_t x = 0; x < wide; x++ ) {

			int32_t base = first + ( x << twice );

			to [ x ] = base < most ? static_cast < uint16_t > ( ( above [ base ] * ( 32 - part ) + above [ base + 1 ] * part + 16 ) >> 5 ) : above [ most ];

		}

	}

}

void films::av1_guess_falling ( const av1_guess_place& at, const uint16_t* left, int32_t step, int32_t twice ) {

	for ( int32_t x = 0; x < 1 << at.wide_log; x++ ) {

		int32_t place = ( x + 1 ) * step;
		const uint16_t* from = left + ( place >> ( 6 - twice ) );
		int32_t part = ( ( place << twice ) >> 1 ) & 31;

		for ( int32_t y = 0; y < 1 << at.high_log; y++ )
			at.to [ y * at.stride + x ] = static_cast < uint16_t > ( ( from [ y << twice ] * ( 32 - part ) + from [ ( y << twice ) + 1 ] * part + 16 ) >> 5 );

	}

}

void films::av1_guess_between ( const av1_guess_place& at, const uint16_t* above, const uint16_t* left, int32_t step_across, int32_t step_down, int32_t twice_above, int32_t twice_left ) {

	for ( int32_t y = 0; y < 1 << at.high_log; y++ )
		for ( int32_t x = 0; x < 1 << at.wide_log; x++ ) {

			const uint16_t* edge = above;
			int32_t place = ( x << 6 ) - ( y + 1 ) * step_across;
			int32_t twice = twice_above;

			if ( place >> ( 6 - twice ) < -( 1 << twice ) ) {

				edge = left;
				place = ( y << 6 ) - ( x + 1 ) * step_down;
				twice = twice_left;

			}

			int32_t base = place >> ( 6 - twice );
			int32_t part = ( ( place * ( 1 << twice ) ) >> 1 ) & 31;

			at.to [ y * at.stride + x ] = static_cast < uint16_t > ( ( edge [ base ] * ( 32 - part ) + edge [ base + 1 ] * part + 16 ) >> 5 );

		}

}

void films::av1_guess_shared ( const av1_decoder& of, av1_tile& tile, const av1_guess_place& at ) {

	const raw_picture& picture = of.frames [ of.now ].picture;
	const uint16_t* luma = picture.planes [ 0 ].data ( );
	int64_t stride = picture.strides [ 0 ];
	int32_t across = of.sequence.across;
	int32_t down = of.sequence.down;
	int32_t wide = 1 << at.wide_log;
	int32_t high = 1 << at.high_log;
	int32_t share = tile.share [ at.plane - 1 ];
	int32_t most = ( 1 << at.depth ) - 1;
	int32_t sum = 0;

	for ( int32_t y = 0; y < high; y++ ) {

		const uint16_t* line = luma + stock::min ( ( at.y + y ) << down, tile.luma_bottom - ( 1 << down ) ) * stride;

		for ( int32_t x = 0; x < wide; x++ ) {

			const uint16_t* from = line + stock::min ( ( at.x + x ) << across, tile.luma_right - ( 1 << across ) );
			int32_t value = from [ 0 ];

			if ( across )
				value += from [ 1 ];

			if ( down )
				value += from [ stride ] + ( across ? from [ stride + 1 ] : 0 );

			value <<= 3 - across - down;
			tile.shared [ y * 32 + x ] = static_cast < int16_t > ( value );
			sum += value;

		}

	}

	int32_t shift = at.wide_log + at.high_log;
	int32_t mean = ( sum + ( 1 << ( shift - 1 ) ) ) >> shift;

	for ( int32_t y = 0; y < high; y++ )
		for ( int32_t x = 0; x < wide; x++ ) {

			int32_t change = share * ( tile.shared [ y * 32 + x ] - mean );
			uint16_t& to = at.to [ y * at.stride + x ];

			change = change < 0 ? -( ( 32 - change ) >> 6 ) : ( change + 32 ) >> 6;
			to = static_cast < uint16_t > ( stock::clamp ( to + change, 0, most ) );

		}

}