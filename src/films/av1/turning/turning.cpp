#include "films/av1/turning/turning.h"
#include "films/av1/tables/quants/quants.h"
#include "films/av1/tables/shapes/shapes.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

int32_t films::av1_cosine ( int32_t angle ) {

	int32_t at = angle & 255;

	if ( at <= 64 )
		return av1_cosines [ at ];

	if ( at <= 128 )
		return -av1_cosines [ 128 - at ];

	return at <= 192 ? -av1_cosines [ at - 128 ] : av1_cosines [ 256 - at ];

}

int32_t films::av1_mirror ( int32_t value, int32_t bits ) {

	int32_t out = 0;

	for ( int32_t i = 0; i < bits; i++ )
		out |= ( ( value >> i ) & 1 ) << ( bits - 1 - i );

	return out;

}

template < typename wide >
void films::av1_rotate ( int32_t*& a, int32_t*& b, int32_t angle, bool swap, int32_t lanes ) {

	const wide even = av1_cosine ( angle );
	const wide odd = av1_cosine ( angle - 64 );
	const wide half = 1 << ( AV1_TURN_FIXED - 1 );
	int32_t* __restrict first = a;
	int32_t* __restrict second = b;

	for ( int32_t i = 0; i < lanes; i++ ) {

		wide x = first [ i ] * even - second [ i ] * odd;
		wide y = first [ i ] * odd + second [ i ] * even;

		first [ i ] = static_cast < int32_t > ( ( x + half ) >> AV1_TURN_FIXED );
		second [ i ] = static_cast < int32_t > ( ( y + half ) >> AV1_TURN_FIXED );

	}

	if ( swap )
		stock::swap ( a, b );

}

void films::av1_cross ( int32_t* a, int32_t* b, int32_t top, int32_t lanes ) {

	int32_t* __restrict first = a;
	int32_t* __restrict second = b;
	const int32_t low = -top - 1;

	for ( int32_t i = 0; i < lanes; i++ ) {

		int32_t sum = first [ i ] + second [ i ];
		int32_t rest = first [ i ] - second [ i ];

		first [ i ] = sum < low ? low : sum > top ? top : sum;
		second [ i ] = rest < low ? low : rest > top ? top : rest;

	}

}

template < typename wide >
void films::av1_turn_even_open ( int32_t** at, int32_t log, int32_t top, int32_t lanes ) {

	if ( log == 6 )
		for ( int32_t i = 0; i < 16; i++ )
			av1_rotate < wide > ( at [ 32 + i ], at [ 63 - i ], 63 - 4 * av1_mirror ( i, 4 ), false, lanes );

	if ( log >= 5 )
		for ( int32_t i = 0; i < 8; i++ )
			av1_rotate < wide > ( at [ 16 + i ], at [ 31 - i ], 6 + ( av1_mirror ( 7 - i, 3 ) << 3 ), false, lanes );

	if ( log == 6 )
		for ( int32_t i = 0; i < 16; i++ )
			av1_cross ( at [ 32 + i * 2 + ( i & 1 ) ], at [ 33 + i * 2 - ( i & 1 ) ], top, lanes );

	if ( log >= 4 )
		for ( int32_t i = 0; i < 4; i++ )
			av1_rotate < wide > ( at [ 8 + i ], at [ 15 - i ], 12 + ( av1_mirror ( 3 - i, 2 ) << 4 ), false, lanes );

	if ( log >= 5 )
		for ( int32_t i = 0; i < 8; i++ )
			av1_cross ( at [ 16 + i * 2 + ( i & 1 ) ], at [ 17 + i * 2 - ( i & 1 ) ], top, lanes );

	if ( log == 6 )
		for ( int32_t i = 0; i < 4; i++ )
			for ( int32_t j = 0; j < 2; j++ )
				av1_rotate < wide > ( at [ 62 - i * 4 - j ], at [ 33 + i * 4 + j ], 60 - 16 * av1_mirror ( i, 2 ) + 64 * j, true, lanes );

	if ( log >= 3 )
		for ( int32_t i = 0; i < 2; i++ )
			av1_rotate < wide > ( at [ 4 + i ], at [ 7 - i ], 56 - 32 * i, false, lanes );

	if ( log >= 4 )
		for ( int32_t i = 0; i < 4; i++ )
			av1_cross ( at [ 8 + i * 2 + ( i & 1 ) ], at [ 9 + i * 2 - ( i & 1 ) ], top, lanes );

	if ( log >= 5 )
		for ( int32_t i = 0; i < 2; i++ )
			for ( int32_t j = 0; j < 2; j++ )
				av1_rotate < wide > ( at [ 30 - 4 * i - j ], at [ 17 + 4 * i + j ], 24 + ( j << 6 ) + ( ( 1 - i ) << 5 ), true, lanes );

	if ( log == 6 )
		for ( int32_t i = 0; i < 16; i++ ) {

			int32_t first = 32 + ( i >> 1 ) * 4 + ( i & 1 );
			int32_t last = 35 + ( i >> 1 ) * 4 - ( i & 1 );

			av1_cross ( at [ i & 2 ? last : first ], at [ i & 2 ? first : last ], top, lanes );

		}

	av1_rotate < wide > ( at [ 0 ], at [ 1 ], 32, true, lanes );
	av1_rotate < wide > ( at [ 2 ], at [ 3 ], 48, false, lanes );

}

template < typename wide >
void films::av1_turn_even_close ( int32_t** at, int32_t log, int32_t top, int32_t lanes ) {

	if ( log >= 3 ) {

		av1_cross ( at [ 4 ], at [ 5 ], top, lanes );
		av1_cross ( at [ 7 ], at [ 6 ], top, lanes );

	}

	if ( log >= 4 )
		for ( int32_t i = 0; i < 2; i++ )
			av1_rotate < wide > ( at [ 14 - i ], at [ 9 + i ], 48 + 64 * i, true, lanes );

	if ( log >= 5 )
		for ( int32_t i = 0; i < 8; i++ ) {

			int32_t first = 16 + ( i >> 1 ) * 4 + ( i & 1 );
			int32_t last = 19 + ( i >> 1 ) * 4 - ( i & 1 );

			av1_cross ( at [ i & 2 ? last : first ], at [ i & 2 ? first : last ], top, lanes );

		}

	if ( log == 6 )
		for ( int32_t i = 0; i < 2; i++ )
			for ( int32_t j = 0; j < 4; j++ )
				av1_rotate < wide > ( at [ 61 - i * 8 - j ], at [ 34 + i * 8 + j ], 56 - i * 32 + ( j >> 1 ) * 64, true, lanes );

	for ( int32_t i = 0; i < 2; i++ )
		av1_cross ( at [ i ], at [ 3 - i ], top, lanes );

	if ( log >= 3 )
		av1_rotate < wide > ( at [ 6 ], at [ 5 ], 32, true, lanes );

	if ( log >= 4 )
		for ( int32_t j = 0; j < 2; j++ ) {

			av1_cross ( at [ 8 + j ], at [ 11 - j ], top, lanes );
			av1_cross ( at [ 15 - j ], at [ 12 + j ], top, lanes );

		}

	if ( log >= 5 )
		for ( int32_t i = 0; i < 4; i++ )
			av1_rotate < wide > ( at [ 29 - i ], at [ 18 + i ], 48 + ( i >> 1 ) * 64, true, lanes );

	if ( log == 6 )
		for ( int32_t i = 0; i < 16; i++ ) {

			int32_t first = 32 + ( i >> 2 ) * 8 + ( i & 3 );
			int32_t last = 39 + ( i >> 2 ) * 8 - ( i & 3 );

			av1_cross ( at [ i & 4 ? last : first ], at [ i & 4 ? first : last ], top, lanes );

		}

	if ( log >= 3 )
		for ( int32_t i = 0; i < 4; i++ )
			av1_cross ( at [ i ], at [ 7 - i ], top, lanes );

	if ( log >= 4 )
		for ( int32_t i = 0; i < 2; i++ )
			av1_rotate < wide > ( at [ 13 - i ], at [ 10 + i ], 32, true, lanes );

	if ( log >= 5 )
		for ( int32_t j = 0; j < 4; j++ ) {

			av1_cross ( at [ 16 + j ], at [ 23 - j ], top, lanes );
			av1_cross ( at [ 31 - j ], at [ 24 + j ], top, lanes );

		}

	if ( log == 6 )
		for ( int32_t i = 0; i < 8; i++ )
			av1_rotate < wide > ( at [ 59 - i ], at [ 36 + i ], i < 4 ? 48 : 112, true, lanes );

	if ( log >= 4 )
		for ( int32_t i = 0; i < 8; i++ )
			av1_cross ( at [ i ], at [ 15 - i ], top, lanes );

	if ( log >= 5 )
		for ( int32_t i = 0; i < 4; i++ )
			av1_rotate < wide > ( at [ 27 - i ], at [ 20 + i ], 32, true, lanes );

	if ( log == 6 )
		for ( int32_t i = 0; i < 8; i++ ) {

			av1_cross ( at [ 32 + i ], at [ 47 - i ], top, lanes );
			av1_cross ( at [ 63 - i ], at [ 48 + i ], top, lanes );

		}

	if ( log >= 5 )
		for ( int32_t i = 0; i < 16; i++ )
			av1_cross ( at [ i ], at [ 31 - i ], top, lanes );

	if ( log == 6 ) {

		for ( int32_t i = 0; i < 8; i++ )
			av1_rotate < wide > ( at [ 55 - i ], at [ 40 + i ], 32, true, lanes );

		for ( int32_t i = 0; i < 32; i++ )
			av1_cross ( at [ i ], at [ 63 - i ], top, lanes );

	}

}

template < typename wide >
void films::av1_turn_even ( int32_t** at, int32_t log, int32_t top, int32_t lanes ) {

	for ( int32_t i = 0; i < 1 << log; i++ ) {

		int32_t other = av1_mirror ( i, log );

		if ( other > i )
			stock::swap ( at [ i ], at [ other ] );

	}

	av1_turn_even_open < wide > ( at, log, top, lanes );
	av1_turn_even_close < wide > ( at, log, top, lanes );

}

template < typename wide >
void films::av1_turn_odd_4 ( int32_t** at, int32_t lanes ) {

	int32_t* __restrict a = at [ 0 ];
	int32_t* __restrict b = at [ 1 ];
	int32_t* __restrict c = at [ 2 ];
	int32_t* __restrict d = at [ 3 ];
	const wide half = 1 << ( AV1_TURN_FIXED - 1 );

	for ( int32_t i = 0; i < lanes; i++ ) {

		wide first = a [ i ];
		wide second = b [ i ];
		wide third = c [ i ];
		wide fourth = d [ i ];
		wide x = AV1_SINE_1 * first + AV1_SINE_4 * third + AV1_SINE_2 * fourth;
		wide y = AV1_SINE_2 * first - AV1_SINE_1 * third - AV1_SINE_4 * fourth;
		wide z = AV1_SINE_3 * second;

		a [ i ] = static_cast < int32_t > ( ( x + z + half ) >> AV1_TURN_FIXED );
		b [ i ] = static_cast < int32_t > ( ( y + z + half ) >> AV1_TURN_FIXED );
		c [ i ] = static_cast < int32_t > ( ( AV1_SINE_3 * ( first - third + fourth ) + half ) >> AV1_TURN_FIXED );
		d [ i ] = static_cast < int32_t > ( ( x + y - z + half ) >> AV1_TURN_FIXED );

	}

}

template < typename wide >
void films::av1_turn_odd ( int32_t** at, int32_t log, int32_t top, int32_t lanes ) {

	int32_t count = 1 << log;
	int32_t* before [ 16 ] = { };

	for ( int32_t i = 0; i < count; i++ )
		before [ i ] = at [ i ];

	for ( int32_t i = 0; i < count; i++ )
		at [ i ] = before [ i & 1 ? i - 1 : count - i - 1 ];

	for ( int32_t i = 0; i < count / 2; i++ )
		av1_rotate < wide > ( at [ 2 * i ], at [ 2 * i + 1 ], log == 3 ? 60 - 16 * i : 62 - 8 * i, true, lanes );

	for ( int32_t i = 0; i < count / 2; i++ )
		av1_cross ( at [ i ], at [ count / 2 + i ], top, lanes );

	if ( log == 4 ) {

		for ( int32_t i = 0; i < 2; i++ ) {

			av1_rotate < wide > ( at [ 8 + 2 * i ], at [ 9 + 2 * i ], 56 - 32 * i, true, lanes );
			av1_rotate < wide > ( at [ 13 + 2 * i ], at [ 12 + 2 * i ], 8 + 32 * i, true, lanes );

		}

		for ( int32_t i = 0; i < 4; i++ ) {

			av1_cross ( at [ i ], at [ 4 + i ], top, lanes );
			av1_cross ( at [ 8 + i ], at [ 12 + i ], top, lanes );

		}

	}

	for ( int32_t j = 0; j < count; j += 8 )
		for ( int32_t i = 0; i < 2; i++ )
			av1_rotate < wide > ( at [ 4 + j + 3 * i ], at [ 5 + j + i ], 48 - 32 * i, true, lanes );

	for ( int32_t j = 0; j < count; j += 4 )
		for ( int32_t i = 0; i < 2; i++ )
			av1_cross ( at [ j + i ], at [ 2 + j + i ], top, lanes );

	for ( int32_t i = 0; i < count / 4; i++ )
		av1_rotate < wide > ( at [ 2 + 4 * i ], at [ 3 + 4 * i ], 32, true, lanes );

	for ( int32_t i = 0; i < count; i++ )
		before [ i ] = at [ i ];

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t a = ( i >> 3 ) & 1;
		int32_t b = ( ( i >> 2 ) ^ ( i >> 3 ) ) & 1;
		int32_t c = ( ( i >> 1 ) ^ ( i >> 2 ) ) & 1;
		int32_t d = ( i ^ ( i >> 1 ) ) & 1;

		at [ i ] = before [ ( ( d << 3 ) | ( c << 2 ) | ( b << 1 ) | a ) >> ( 4 - log ) ];

		for ( int32_t k = 0; ( i & 1 ) && k < lanes; k++ )
			at [ i ] [ k ] = -at [ i ] [ k ];

	}

}

template < typename wide >
void films::av1_turn_none ( int32_t** at, int32_t log, int32_t lanes ) {

	const wide by = log == 2 ? 5793 : log == 3 ? 8192 : log == 4 ? 11586 : 16384;

	for ( int32_t i = 0; i < 1 << log; i++ ) {

		int32_t* __restrict line = at [ i ];

		if ( log & 1 )
			for ( int32_t k = 0; k < lanes; k++ )
				line [ k ] = line [ k ] * ( log == 3 ? 2 : 4 );
		else
			for ( int32_t k = 0; k < lanes; k++ )
				line [ k ] = static_cast < int32_t > ( ( line [ k ] * by + 2048 ) >> AV1_TURN_FIXED );

	}

}

void films::av1_turn_lossless ( int32_t** at, int32_t shift, int32_t lanes ) {

	for ( int32_t i = 0; i < lanes; i++ ) {

		int32_t a = at [ 0 ] [ i ] >> shift;
		int32_t c = at [ 1 ] [ i ] >> shift;
		int32_t d = at [ 2 ] [ i ] >> shift;
		int32_t b = at [ 3 ] [ i ] >> shift;

		a += c;
		d -= b;

		int32_t half = ( a - d ) >> 1;

		b = half - b;
		c = half - c;
		at [ 0 ] [ i ] = a - b;
		at [ 1 ] [ i ] = b;
		at [ 2 ] [ i ] = c;
		at [ 3 ] [ i ] = d + c;

	}

}

template < typename wide >
void films::av1_turn_line ( int32_t** at, av1_turn_kind kind, int32_t log, int32_t top, int32_t lanes ) {

	if ( kind == av1_turn_kind::EVEN )
		av1_turn_even < wide > ( at, log, top, lanes );
	else if ( kind == av1_turn_kind::NONE )
		av1_turn_none < wide > ( at, log, lanes );
	else if ( log == 2 )
		av1_turn_odd_4 < wide > ( at, lanes );
	else
		av1_turn_odd < wide > ( at, log, top, lanes );

}

template < typename wide >
void films::av1_turn_block ( av1_tile& tile, int32_t tx, int32_t type, uint16_t* to, int64_t stride, int32_t depth ) {

	int32_t wide_log = av1_tx_wide_log [ tx ];
	int32_t high_log = av1_tx_high_log [ tx ];
	int32_t across = 1 << wide_log;
	int32_t down = 1 << high_log;
	int32_t kept = stock::min ( across, AV1_TURN_SIDE );
	int32_t rows = tile.level_rows;
	int32_t shift = tile.lossless ? 0 : av1_row_shift [ tx ];
	int32_t top = ( 1 << ( stock::max ( depth + 6, 16 ) - 1 ) ) - 1;
	bool thin = wide_log - high_log == 1 || high_log - wide_log == 1;
	int32_t* first = tile.turned [ 0 ];
	int32_t* second = tile.turned [ 1 ];
	int32_t* at [ 64 ] = { };

	stock::bytes_zero ( first, static_cast < int64_t > ( across ) * rows * 4 );

	for ( int32_t i = 0; i < across; i++ )
		at [ i ] = first + i * rows;

	for ( int32_t y = 0; y < rows; y++ ) {

		int32_t* line = tile.levels + y * kept;

		for ( int32_t x = 0; x < tile.level_cols; x++ ) {

			at [ x ] [ y ] = thin ? static_cast < int32_t > ( ( line [ x ] * static_cast < wide > ( AV1_TURN_THIN ) + 2048 ) >> AV1_TURN_FIXED ) : line [ x ];
			line [ x ] = 0;

		}

	}

	if ( tile.lossless )
		av1_turn_lossless ( at, 2, rows );
	else
		av1_turn_line < wide > ( at, av1_turns_across [ type ], wide_log, ( 1 << ( depth + 7 ) ) - 1, rows );

	int32_t half = shift ? 1 << ( shift - 1 ) : 0;

	for ( int32_t y = 0; y < rows; y++ )
		for ( int32_t x = 0; x < across; x++ )
			second [ y * across + x ] = stock::clamp ( ( at [ x ] [ y ] + half ) >> shift, -top - 1, top );

	stock::bytes_zero ( second + rows * across, static_cast < int64_t > ( down - rows ) * across * 4 );

	for ( int32_t i = 0; i < down; i++ )
		at [ i ] = second + i * across;

	if ( tile.lossless )
		av1_turn_lossless ( at, 0, across );
	else
		av1_turn_line < wide > ( at, av1_turns_down [ type ], high_log, top, across );

	bool flip_down = type == 4 || type == 6 || type == 8 || type == 14;
	bool flip_across = type == 5 || type == 6 || type == 7 || type == 15;
	int32_t most = ( 1 << depth ) - 1;
	int32_t last = tile.lossless ? 0 : 4;
	int32_t last_half = tile.lossless ? 0 : 8;

	for ( int32_t y = 0; y < down; y++ ) {

		uint16_t* __restrict out = to + ( flip_down ? down - 1 - y : y ) * stride;
		const int32_t* from = at [ y ];

		if ( flip_across )
			for ( int32_t x = 0; x < across; x++ ) {

				int32_t value = out [ across - 1 - x ] + ( ( from [ x ] + last_half ) >> last );

				out [ across - 1 - x ] = static_cast < uint16_t > ( value < 0 ? 0 : value > most ? most : value );

			}
		else
			for ( int32_t x = 0; x < across; x++ ) {

				int32_t value = out [ x ] + ( ( from [ x ] + last_half ) >> last );

				out [ x ] = static_cast < uint16_t > ( value < 0 ? 0 : value > most ? most : value );

			}

	}

}

void films::av1_turn ( av1_tile& tile, int32_t tx, int32_t type, uint16_t* to, int64_t stride, int32_t depth ) {

	if ( tile.level_rows == 0 )
		return;

	if ( depth > 10 )
		av1_turn_block < int64_t > ( tile, tx, type, to, stride, depth );
	else
		av1_turn_block < int32_t > ( tile, tx, type, to, stride, depth );

}