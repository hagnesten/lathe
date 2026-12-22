#include "films/vp9/turning/turning.h"
#include "films/vp9/tables/tables.h"
#include "stock/essentials/basics/basics.h"

int32_t films::vp9_cosine ( int32_t angle ) {

	int32_t at = angle & 127;

	if ( at <= 32 )
		return vp9_cosines [ at ];

	if ( at <= 64 )
		return -vp9_cosines [ 64 - at ];

	return at <= 96 ? -vp9_cosines [ at - 64 ] : vp9_cosines [ 128 - at ];

}

int32_t films::vp9_mirror ( int32_t value, int32_t bits ) {

	int32_t out = 0;

	for ( int32_t i = 0; i < bits; i++ )
		out |= ( ( value >> i ) & 1 ) << ( bits - 1 - i );

	return out;

}

template < typename cell, typename wide >
void films::vp9_rotate ( cell*& a, cell*& b, int32_t angle, bool swap, int32_t lanes ) {

	const wide half = 1 << ( VP9_TURN_FIXED - 1 );
	const wide along = vp9_cosine ( angle );
	const wide over = vp9_cosine ( angle - 32 );
	cell* __restrict one = a;
	cell* __restrict two = b;

	for ( int32_t k = 0; k < lanes; k++ ) {

		wide x = one [ k ] * along - two [ k ] * over;
		wide y = one [ k ] * over + two [ k ] * along;

		one [ k ] = static_cast < cell > ( ( x + half ) >> VP9_TURN_FIXED );
		two [ k ] = static_cast < cell > ( ( y + half ) >> VP9_TURN_FIXED );

	}

	if ( swap )
		stock::swap ( a, b );

}

template < typename cell, typename wide >
void films::vp9_cross ( cell* a, cell* b, int32_t lanes ) {

	cell* __restrict one = a;
	cell* __restrict two = b;

	for ( int32_t k = 0; k < lanes; k++ ) {

		wide x = one [ k ];
		wide y = two [ k ];

		one [ k ] = static_cast < cell > ( x + y );
		two [ k ] = static_cast < cell > ( x - y );

	}

}

template < typename cell, typename wide >
void films::vp9_rotate_pairs ( cell*& a, cell*& b, cell*& c, cell*& d, int32_t first, int32_t second, int32_t lanes ) {

	const wide half = 1 << ( VP9_TURN_FIXED - 1 );
	const wide along [ 2 ] = { vp9_cosine ( first ), vp9_cosine ( second ) };
	const wide over [ 2 ] = { vp9_cosine ( first - 32 ), vp9_cosine ( second - 32 ) };
	cell* __restrict one = a;
	cell* __restrict two = b;
	cell* __restrict three = c;
	cell* __restrict four = d;

	for ( int32_t k = 0; k < lanes; k++ ) {

		wide x = one [ k ] * over [ 0 ] + two [ k ] * along [ 0 ];
		wide y = one [ k ] * along [ 0 ] - two [ k ] * over [ 0 ];
		wide z = three [ k ] * over [ 1 ] + four [ k ] * along [ 1 ];
		wide w = three [ k ] * along [ 1 ] - four [ k ] * over [ 1 ];

		one [ k ] = static_cast < cell > ( ( x + z + half ) >> VP9_TURN_FIXED );
		two [ k ] = static_cast < cell > ( ( y + w + half ) >> VP9_TURN_FIXED );
		three [ k ] = static_cast < cell > ( ( x - z + half ) >> VP9_TURN_FIXED );
		four [ k ] = static_cast < cell > ( ( y - w + half ) >> VP9_TURN_FIXED );

	}

}

template < typename cell, typename wide >
void films::vp9_turn_even ( cell** at, int32_t log, int32_t lanes ) {

	int32_t count = 1 << log;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t other = vp9_mirror ( i, log );

		if ( other > i )
			stock::swap ( at [ i ], at [ other ] );

	}

	vp9_turn_even_core < cell, wide > ( at, log, lanes );

}

template < typename cell, typename wide >
void films::vp9_turn_even_core ( cell** at, int32_t log, int32_t lanes ) {

	int32_t whole = 1 << log;
	int32_t half = whole >> 1;
	int32_t quarter = whole >> 2;
	int32_t eighth = whole >> 3;

	if ( log == 2 )
		vp9_rotate < cell, wide > ( at [ 0 ], at [ 1 ], 16, true, lanes );
	else
		vp9_turn_even_core < cell, wide > ( at, log - 1, lanes );

	for ( int32_t i = 0; i < quarter; i++ )
		vp9_rotate < cell, wide > ( at [ half + i ], at [ whole - 1 - i ], 32 - vp9_mirror ( half + i, 5 ), false, lanes );

	for ( int32_t i = 0; i < eighth; i++ ) {

		vp9_cross < cell, wide > ( at [ half + 4 * i ], at [ half + 1 + 4 * i ], lanes );
		vp9_cross < cell, wide > ( at [ half + 3 + 4 * i ], at [ half + 2 + 4 * i ], lanes );

	}

	if ( log == 5 ) {

		for ( int32_t i = 0; i < 2; i++ )
			for ( int32_t j = 0; j < 2; j++ )
				vp9_rotate < cell, wide > ( at [ whole - log + 3 - quarter * j - 4 * i ], at [ half + log - 4 + quarter * j + 4 * i ], 28 - 16 * i + 56 * j, true, lanes );

		for ( int32_t i = 0; i < 2; i++ )
			for ( int32_t j = 0; j < 4; j++ ) {

				int32_t a = half + eighth * j + i;
				int32_t b = half + quarter - 5 + eighth * j - i;

				vp9_cross < cell, wide > ( at [ j & 1 ? b : a ], at [ j & 1 ? a : b ], lanes );

			}

	}

	if ( log >= 4 ) {

		for ( int32_t i = 0; i <= ( log == 5 ? 1 : 0 ); i++ )
			for ( int32_t j = 0; j < 2; j++ )
				vp9_rotate < cell, wide > ( at [ whole - log + 2 - i - quarter * j ], at [ half + log - 3 + i + quarter * j ], 24 + 48 * j, true, lanes );

		for ( int32_t i = 0; i < 2 * log - 6; i++ )
			for ( int32_t j = 0; j < 2; j++ ) {

				int32_t a = half + quarter * j + i;
				int32_t b = half + quarter - 1 + quarter * j - i;

				vp9_cross < cell, wide > ( at [ j ? b : a ], at [ j ? a : b ], lanes );

			}

	}

	for ( int32_t i = 0; i < eighth; i++ )
		vp9_rotate < cell, wide > ( at [ whole - eighth - 1 - i ], at [ half + eighth + i ], 16, true, lanes );

	for ( int32_t i = 0; i < half; i++ )
		vp9_cross < cell, wide > ( at [ i ], at [ whole - 1 - i ], lanes );

}

template < typename cell, typename wide >
void films::vp9_turn_odd ( cell** at, int32_t log, int32_t lanes ) {

	if ( log == 2 ) {

		vp9_turn_odd_4 < cell, wide > ( at, lanes );
		return;

	}

	int32_t count = 1 << log;
	cell* given [ 16 ] = { };

	for ( int32_t i = 0; i < count; i++ )
		given [ i ] = at [ i ];

	for ( int32_t i = 0; i < count / 2; i++ ) {

		at [ 2 * i ] = given [ count - 1 - 2 * i ];
		at [ 2 * i + 1 ] = given [ 2 * i ];

	}

	if ( log == 3 )
		vp9_turn_odd_8 < cell, wide > ( at, lanes );
	else
		vp9_turn_odd_16 < cell, wide > ( at, lanes );

	for ( int32_t i = 0; i < count; i++ )
		given [ i ] = at [ i ];

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t gray = i ^ ( i >> 1 );

		at [ i ] = given [ vp9_mirror ( gray, log ) ];

	}

	for ( int32_t i = 1; i < count; i += 2 )
		if ( log == 3 || i == 1 || i == 3 || i == 13 || i == 15 )
			for ( int32_t k = 0; k < lanes; k++ )
				at [ i ] [ k ] = static_cast < cell > ( -static_cast < wide > ( at [ i ] [ k ] ) );

}

template < typename cell, typename wide >
void films::vp9_turn_odd_4 ( cell** at, int32_t lanes ) {

	const int64_t half = 1 << ( VP9_TURN_FIXED - 1 );

	for ( int32_t k = 0; k < lanes; k++ ) {

		int64_t a = at [ 0 ] [ k ];
		int64_t b = at [ 1 ] [ k ];
		int64_t c = at [ 2 ] [ k ];
		int64_t d = at [ 3 ] [ k ];
		int64_t x = VP9_SINE_1 * a + VP9_SINE_4 * c + VP9_SINE_2 * d;
		int64_t y = VP9_SINE_2 * a - VP9_SINE_1 * c - VP9_SINE_4 * d;
		int64_t z = VP9_SINE_3 * b;

		at [ 0 ] [ k ] = static_cast < cell > ( ( x + z + half ) >> VP9_TURN_FIXED );
		at [ 1 ] [ k ] = static_cast < cell > ( ( y + z + half ) >> VP9_TURN_FIXED );
		at [ 2 ] [ k ] = static_cast < cell > ( ( VP9_SINE_3 * ( a - c + d ) + half ) >> VP9_TURN_FIXED );
		at [ 3 ] [ k ] = static_cast < cell > ( ( x + y - z + half ) >> VP9_TURN_FIXED );

	}

}

template < typename cell, typename wide >
void films::vp9_turn_odd_8 ( cell** at, int32_t lanes ) {

	for ( int32_t i = 0; i < 2; i++ )
		vp9_rotate_pairs < cell, wide > ( at [ 2 * i ], at [ 2 * i + 1 ], at [ 4 + 2 * i ], at [ 5 + 2 * i ], 30 - 8 * i, 14 - 8 * i, lanes );

	vp9_rotate_pairs < cell, wide > ( at [ 4 ], at [ 5 ], at [ 6 ], at [ 7 ], 24, -8, lanes );

	for ( int32_t i = 0; i < 2; i++ )
		vp9_cross < cell, wide > ( at [ i ], at [ 2 + i ], lanes );

	for ( int32_t i = 0; i < 2; i++ )
		vp9_rotate < cell, wide > ( at [ 2 + 4 * i ], at [ 3 + 4 * i ], 16, true, lanes );

}

template < typename cell, typename wide >
void films::vp9_turn_odd_16 ( cell** at, int32_t lanes ) {

	for ( int32_t i = 0; i < 4; i++ )
		vp9_rotate_pairs < cell, wide > ( at [ 2 * i ], at [ 2 * i + 1 ], at [ 8 + 2 * i ], at [ 9 + 2 * i ], 31 - 4 * i, 15 - 4 * i, lanes );

	for ( int32_t i = 0; i < 2; i++ )
		vp9_rotate_pairs < cell, wide > ( at [ 8 + 2 * i ], at [ 9 + 2 * i ], at [ 12 + 2 * i ], at [ 13 + 2 * i ], 28 - 16 * i, -4 - 16 * i, lanes );

	for ( int32_t i = 0; i < 4; i++ )
		vp9_cross < cell, wide > ( at [ i ], at [ 4 + i ], lanes );

	for ( int32_t i = 0; i < 2; i++ )
		vp9_rotate_pairs < cell, wide > ( at [ 4 + 8 * i ], at [ 5 + 8 * i ], at [ 6 + 8 * i ], at [ 7 + 8 * i ], 24, -8, lanes );

	for ( int32_t i = 0; i < 2; i++ )
		for ( int32_t j = 0; j < 2; j++ )
			vp9_cross < cell, wide > ( at [ 8 * j + i ], at [ 2 + 8 * j + i ], lanes );

	for ( int32_t i = 0; i < 2; i++ )
		for ( int32_t j = 0; j < 2; j++ )
			vp9_rotate < cell, wide > ( at [ 2 + 4 * j + 8 * i ], at [ 3 + 4 * j + 8 * i ], 48 + 64 * ( i ^ j ), false, lanes );

}

template < typename cell, typename wide >
void films::vp9_turn_lossless ( cell** at, int32_t shift, int32_t lanes ) {

	for ( int32_t k = 0; k < lanes; k++ ) {

		wide a = at [ 0 ] [ k ] >> shift;
		wide c = at [ 1 ] [ k ] >> shift;
		wide d = at [ 2 ] [ k ] >> shift;
		wide b = at [ 3 ] [ k ] >> shift;

		a += c;
		d -= b;

		wide e = ( a - d ) >> 1;

		b = e - b;
		c = e - c;
		at [ 0 ] [ k ] = static_cast < cell > ( a - b );
		at [ 1 ] [ k ] = static_cast < cell > ( b );
		at [ 2 ] [ k ] = static_cast < cell > ( c );
		at [ 3 ] [ k ] = static_cast < cell > ( d + c );

	}

}

template < typename cell, typename wide >
void films::vp9_turn_block ( const int32_t* levels, int32_t log, int32_t type, int32_t last_row, int32_t last_col, uint16_t* to, int64_t stride, int32_t depth ) {

	cell across [ VP9_TURN_SIDE * VP9_TURN_SIDE ];
	cell down [ VP9_TURN_SIDE * VP9_TURN_SIDE ];
	cell* at [ VP9_TURN_SIDE ];
	const wide most = ( 1 << depth ) - 1;
	int32_t side = 1 << log;
	int32_t shift = type == VP9_TURN_LOSSLESS ? 0 : stock::min ( 6, log + 2 );
	int32_t lanes = last_row + 1;

	for ( int32_t j = 0; j < side; j++ ) {

		at [ j ] = across + j * side;

		for ( int32_t k = 0; k < lanes; k++ )
			at [ j ] [ k ] = static_cast < cell > ( j <= last_col ? levels [ j * side + k ] : 0 );

	}

	if ( type == VP9_TURN_LOSSLESS )
		vp9_turn_lossless < cell, wide > ( at, 2, lanes );
	else if ( type & 2 )
		vp9_turn_odd < cell, wide > ( at, log, lanes );
	else
		vp9_turn_even < cell, wide > ( at, log, lanes );

	for ( int32_t i = 0; i < side; i++ )
		for ( int32_t j = 0; j < side; j++ )
			down [ i * side + j ] = i < lanes ? at [ j ] [ i ] : static_cast < cell > ( 0 );

	for ( int32_t i = 0; i < side; i++ )
		at [ i ] = down + i * side;

	if ( type == VP9_TURN_LOSSLESS )
		vp9_turn_lossless < cell, wide > ( at, 0, side );
	else if ( type & 1 )
		vp9_turn_odd < cell, wide > ( at, log, side );
	else
		vp9_turn_even < cell, wide > ( at, log, side );

	const wide half = shift > 0 ? 1 << ( shift - 1 ) : 0;

	for ( int32_t i = 0; i < side; i++ ) {

		uint16_t* out = to + i * stride;
		const cell* by = at [ i ];

		for ( int32_t j = 0; j < side; j++ ) {

			wide value = out [ j ] + ( ( by [ j ] + half ) >> shift );

			out [ j ] = static_cast < uint16_t > ( value < 0 ? 0 : value > most ? most : value );

		}

	}

}

void films::vp9_turn ( const int32_t* levels, int32_t log, int32_t type, int32_t last_row, int32_t last_col, uint16_t* to, int64_t stride, int32_t depth ) {

	if ( type == 0 && last_row == 0 && last_col == 0 ) {

		const int64_t half = 1 << ( VP9_TURN_FIXED - 1 );
		const int32_t most = ( 1 << depth ) - 1;
		int32_t side = 1 << log;
		int32_t shift = stock::min ( 6, log + 2 );
		int64_t once = ( levels [ 0 ] * static_cast < int64_t > ( vp9_cosines [ 16 ] ) + half ) >> VP9_TURN_FIXED;
		int64_t twice = ( once * vp9_cosines [ 16 ] + half ) >> VP9_TURN_FIXED;
		int32_t add = static_cast < int32_t > ( ( twice + ( 1ll << ( shift - 1 ) ) ) >> shift );

		for ( int32_t i = 0; i < side; i++ ) {

			uint16_t* out = to + i * stride;

			for ( int32_t j = 0; j < side; j++ )
				out [ j ] = static_cast < uint16_t > ( stock::clamp ( out [ j ] + add, 0, most ) );

		}

		return;

	}

	if ( depth == 8 )
		vp9_turn_block < int16_t, int32_t > ( levels, log, type, last_row, last_col, to, stride, depth );
	else
		vp9_turn_block < int32_t, int64_t > ( levels, log, type, last_row, last_col, to, stride, depth );

}