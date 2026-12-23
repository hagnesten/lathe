#include "films/av1/dering/dering.h"
#include "films/av1/tables/filters/filters.h"
#include "jobs/loops/loops.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

void films::av1_dering_frame ( av1_decoder& of, const raw_picture& from, raw_picture& to, jobs::pool& on ) {

	int32_t bands = ( of.head.rows + AV1_DERING_CELLS - 1 ) / AV1_DERING_CELLS;

	jobs::parallel_for ( on, bands, 1, [ & ] ( const jobs::piece& part ) {

		for ( int64_t i = part.begin; i < part.end; i++ )
			av1_dering_band ( of, from, to, static_cast < int32_t > ( i ) );

	} );

}

void films::av1_dering_band ( const av1_decoder& of, const raw_picture& from, raw_picture& to, int32_t band ) {

	const av1_head& head = of.head;
	int32_t start = band * AV1_DERING_CELLS;
	int32_t end = stock::min ( start + AV1_DERING_CELLS, head.rows );
	int32_t across = ( head.cols + AV1_DERING_CELLS - 1 ) / AV1_DERING_CELLS;

	for ( int32_t plane = 0; plane < ( of.sequence.gray ? 1 : 3 ); plane++ ) {

		int32_t down = plane ? of.sequence.down : 0;
		int64_t stride = from.strides [ plane ];
		int64_t top = ( start * 4 ) >> down;
		int64_t bottom = ( end * 4 ) >> down;

		stock::bytes_copy ( to.planes [ plane ].data ( ) + top * stride, from.planes [ plane ].data ( ) + top * stride, ( bottom - top ) * stride * 2 );

	}

	for ( int32_t row = start; row < end; row += 2 )
		for ( int32_t col = 0; col < head.cols; col += 2 ) {

			int32_t which = of.derings.data ( ) [ band * across + col / AV1_DERING_CELLS ];

			if ( which >= 0 )
				av1_dering_square ( of, from, to, row, col, which );

		}

}

void films::av1_dering_square ( const av1_decoder& of, const raw_picture& from, raw_picture& to, int32_t row, int32_t col, int32_t which ) {

	const av1_head& head = of.head;
	bool skip = true;

	for ( int32_t i = 0; i < 4; i++ ) {

		const av1_block* one = av1_block_at ( of, row + ( i >> 1 ), col + ( i & 1 ) );

		skip = skip && one && one->skip;

	}

	if ( skip )
		return;

	int32_t up = of.sequence.depth - 8;
	int32_t rough = 0;
	int32_t way = av1_dering_way ( from, row, col, rough );
	av1_dering by;

	by.row = row;
	by.col = col;
	by.first = head.dering_luma [ which ] [ 0 ] << up;
	by.second = head.dering_luma [ which ] [ 1 ] << up;
	by.way = by.first ? way : 0;
	by.damp = head.dering_damp + up;

	int32_t busy = rough >> 6 ? stock::min ( 31 - __builtin_clz ( static_cast < uint32_t > ( rough >> 6 ) ), 12 ) : 0;

	by.first = rough ? ( by.first * ( 4 + busy ) + 8 ) >> 4 : 0;
	av1_dering_run ( of, from, to, by );

	if ( of.sequence.gray )
		return;

	by.first = head.dering_color [ which ] [ 0 ] << up;
	by.second = head.dering_color [ which ] [ 1 ] << up;
	by.way = by.first ? av1_dering_colors [ of.sequence.across ] [ of.sequence.down ] [ way ] : 0;
	by.damp--;

	for ( by.plane = 1; by.plane < 3; by.plane++ )
		av1_dering_run ( of, from, to, by );

}

int32_t films::av1_dering_way ( const raw_picture& from, int32_t row, int32_t col, int32_t& rough ) {

	const int32_t shares [ 9 ] = { 0, 840, 420, 280, 210, 168, 140, 120, 105 };
	int32_t sums [ 8 ] [ 15 ] = { };
	int32_t costs [ 8 ] = { };
	int64_t stride = from.strides [ 0 ];
	const uint16_t* at = from.planes [ 0 ].data ( ) + row * 4 * stride + col * 4;
	int32_t shift = from.depth - 8;
	int32_t best = 0;

	for ( int32_t i = 0; i < 8; i++ )
		for ( int32_t j = 0; j < 8; j++ ) {

			int32_t x = ( at [ i * stride + j ] >> shift ) - 128;

			sums [ 0 ] [ i + j ] += x;
			sums [ 1 ] [ i + j / 2 ] += x;
			sums [ 2 ] [ i ] += x;
			sums [ 3 ] [ 3 + i - j / 2 ] += x;
			sums [ 4 ] [ 7 + i - j ] += x;
			sums [ 5 ] [ 3 - i / 2 + j ] += x;
			sums [ 6 ] [ j ] += x;
			sums [ 7 ] [ i / 2 + j ] += x;

		}

	for ( int32_t i = 0; i < 8; i++ ) {

		costs [ 2 ] += sums [ 2 ] [ i ] * sums [ 2 ] [ i ] * shares [ 8 ];
		costs [ 6 ] += sums [ 6 ] [ i ] * sums [ 6 ] [ i ] * shares [ 8 ];

	}

	for ( int32_t k = 0; k < 8; k += 4 )
		for ( int32_t i = 0; i < 8; i++ )
			costs [ k ] += ( sums [ k ] [ i ] * sums [ k ] [ i ] + ( i < 7 ? sums [ k ] [ 14 - i ] * sums [ k ] [ 14 - i ] : 0 ) ) * shares [ i + 1 ];

	for ( int32_t k = 1; k < 8; k += 2 ) {

		for ( int32_t j = 0; j < 5; j++ )
			costs [ k ] += sums [ k ] [ 3 + j ] * sums [ k ] [ 3 + j ] * shares [ 8 ];

		for ( int32_t j = 0; j < 3; j++ )
			costs [ k ] += ( sums [ k ] [ j ] * sums [ k ] [ j ] + sums [ k ] [ 10 - j ] * sums [ k ] [ 10 - j ] ) * shares [ 2 * j + 2 ];

	}

	for ( int32_t i = 1; i < 8; i++ )
		if ( costs [ i ] > costs [ best ] )
			best = i;

	rough = ( costs [ best ] - costs [ ( best + 4 ) & 7 ] ) >> 10;

	return best;

}

int32_t films::av1_dering_pull ( int32_t gap, int32_t strength, int32_t shift ) {

	int32_t far = gap < 0 ? -gap : gap;
	int32_t left = strength - ( far >> shift );
	int32_t size = left < 0 ? 0 : left < far ? left : far;

	return gap < 0 ? -size : size;

}

void films::av1_dering_run ( const av1_decoder& of, const raw_picture& from, raw_picture& to, const av1_dering& by ) {

	const int32_t firsts [ 2 ] [ 2 ] = { { 4, 2 }, { 3, 3 } };
	const int32_t seconds [ 2 ] = { 2, 1 };

	if ( by.first == 0 && by.second == 0 )
		return;

	int32_t across = by.plane ? of.sequence.across : 0;
	int32_t down = by.plane ? of.sequence.down : 0;
	int64_t stride = from.strides [ by.plane ];
	int32_t left = ( by.col * 4 ) >> across;
	int32_t top = ( by.row * 4 ) >> down;
	int32_t right = ( of.head.cols * 4 ) >> across;
	int32_t bottom = ( of.head.rows * 4 ) >> down;
	const uint16_t* source = from.planes [ by.plane ].data ( );
	uint16_t* out = to.planes [ by.plane ].data ( );
	const int32_t ( &taps ) [ 2 ] = firsts [ ( by.first >> ( of.sequence.depth - 8 ) ) & 1 ];
	int32_t first_shift = by.first ? stock::max ( 0, by.damp - ( 31 - __builtin_clz ( static_cast < uint32_t > ( by.first ) ) ) ) : 0;
	int32_t second_shift = by.second ? stock::max ( 0, by.damp - ( 31 - __builtin_clz ( static_cast < uint32_t > ( by.second ) ) ) ) : 0;
	int32_t ways [ 3 ] = { by.way, ( by.way + 6 ) & 7, ( by.way + 2 ) & 7 };

	for ( int32_t y = top; y < top + ( AV1_DERING_SIDE >> down ); y++ )
		for ( int32_t x = left; x < left + ( AV1_DERING_SIDE >> across ); x++ ) {

			int32_t middle = source [ y * stride + x ];
			int32_t most = middle;
			int32_t least = middle;
			int32_t sum = 0;

			for ( int32_t w = 0; w < 3; w++ ) {

				int32_t strength = w ? by.second : by.first;
				int32_t shift = w ? second_shift : first_shift;

				for ( int32_t k = 0; k < 2; k++ ) {

					int32_t step_y = av1_dering_places [ ways [ w ] ] [ k ] [ 0 ];
					int32_t step_x = av1_dering_places [ ways [ w ] ] [ k ] [ 1 ];

					for ( int32_t sign = -1; sign < 2; sign += 2 ) {

						int32_t near_y = y + sign * step_y;
						int32_t near_x = x + sign * step_x;

						if ( near_y < 0 || near_x < 0 || near_y >= bottom || near_x >= right )
							continue;

						int32_t value = source [ near_y * stride + near_x ];

						if ( strength )
							sum += ( w ? seconds [ k ] : taps [ k ] ) * av1_dering_pull ( value - middle, strength, shift );

						most = stock::max ( most, value );
						least = stock::min ( least, value );

					}

				}

			}

			out [ y * stride + x ] = static_cast < uint16_t > ( stock::clamp ( middle + ( ( 8 + sum - ( sum < 0 ? 1 : 0 ) ) >> 4 ), least, most ) );

		}

}