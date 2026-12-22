#include "films/coding/waves/waves.h"
#include "stock/essentials/basics/basics.h"

#define WAVES_1 4017
#define WAVES_2 3784
#define WAVES_3 3406
#define WAVES_4 2896
#define WAVES_5 2276
#define WAVES_6 1567
#define WAVES_7 799
#define WAVES_BITS 13
#define WAVES_SPARE 3

constinit const uint8_t films::waves_order [ WAVES_BLOCK ] = {
	0, 1, 8, 16, 9, 2, 3, 10,
	17, 24, 32, 25, 18, 11, 4, 5,
	12, 19, 26, 33, 40, 48, 41, 34,
	27, 20, 13, 6, 7, 14, 21, 28,
	35, 42, 49, 56, 57, 50, 43, 36,
	29, 22, 15, 23, 30, 37, 44, 51,
	58, 59, 52, 45, 38, 31, 39, 46,
	53, 60, 61, 54, 47, 55, 62, 63
};

void films::waves_apart ( const uint8_t* from, int64_t stride, int32_t* out ) {

	for ( int32_t y = 0; y < WAVES_SIDE; y++ )
		for ( int32_t x = 0; x < WAVES_SIDE; x++ )
			out [ y * WAVES_SIDE + x ] = from [ y * stride + x ] - 128;

	waves_split ( out, WAVES_BITS - WAVES_SPARE );
	waves_turn ( out );
	waves_split ( out, WAVES_BITS + WAVES_SPARE );
	waves_turn ( out );

}

void films::waves_together ( int32_t* values, uint8_t* to, int64_t stride ) {

	waves_join ( values, WAVES_BITS - WAVES_SPARE );
	waves_turn ( values );
	waves_join ( values, WAVES_BITS + WAVES_SPARE );
	waves_turn ( values );

	for ( int32_t y = 0; y < WAVES_SIDE; y++ ) {

		for ( int32_t x = 0; x < WAVES_SIDE; x++ ) {

			int32_t value = values [ y * WAVES_SIDE + x ] + 128;

			to [ y * stride + x ] = static_cast < uint8_t > ( value < 0 ? 0 : value > 255 ? 255 : value );

		}

	}

}

void films::waves_flat ( int32_t first, uint8_t* to, int64_t stride ) {

	uint8_t value = static_cast < uint8_t > ( stock::clamp ( ( ( first + 4 ) >> 3 ) + 128, 0, 255 ) );

	for ( int32_t y = 0; y < WAVES_SIDE; y++ )
		for ( int32_t x = 0; x < WAVES_SIDE; x++ )
			to [ y * stride + x ] = value;

}

void films::waves_split ( int32_t* v, int32_t shift ) {

	const int32_t half = 1 << ( shift - 1 );

	for ( int32_t i = 0; i < WAVES_SIDE; i++ ) {

		int32_t s0 = v [ i ] + v [ 56 + i ];
		int32_t s1 = v [ 8 + i ] + v [ 48 + i ];
		int32_t s2 = v [ 16 + i ] + v [ 40 + i ];
		int32_t s3 = v [ 24 + i ] + v [ 32 + i ];
		int32_t d0 = v [ i ] - v [ 56 + i ];
		int32_t d1 = v [ 8 + i ] - v [ 48 + i ];
		int32_t d2 = v [ 16 + i ] - v [ 40 + i ];
		int32_t d3 = v [ 24 + i ] - v [ 32 + i ];

		v [ i ] = ( ( s0 + s1 + s2 + s3 ) * WAVES_4 + half ) >> shift;
		v [ 32 + i ] = ( ( s0 - s1 - s2 + s3 ) * WAVES_4 + half ) >> shift;
		v [ 16 + i ] = ( ( s0 - s3 ) * WAVES_2 + ( s1 - s2 ) * WAVES_6 + half ) >> shift;
		v [ 48 + i ] = ( ( s0 - s3 ) * WAVES_6 - ( s1 - s2 ) * WAVES_2 + half ) >> shift;
		v [ 8 + i ] = ( d0 * WAVES_1 + d1 * WAVES_3 + d2 * WAVES_5 + d3 * WAVES_7 + half ) >> shift;
		v [ 24 + i ] = ( d0 * WAVES_3 - d1 * WAVES_7 - d2 * WAVES_1 - d3 * WAVES_5 + half ) >> shift;
		v [ 40 + i ] = ( d0 * WAVES_5 - d1 * WAVES_1 + d2 * WAVES_7 + d3 * WAVES_3 + half ) >> shift;
		v [ 56 + i ] = ( d0 * WAVES_7 - d1 * WAVES_5 + d2 * WAVES_3 - d3 * WAVES_1 + half ) >> shift;

	}

}

void films::waves_join ( int32_t* v, int32_t shift ) {

	const int32_t half = 1 << ( shift - 1 );

	for ( int32_t i = 0; i < WAVES_SIDE; i++ ) {

		int32_t sum = ( v [ i ] + v [ 32 + i ] ) * WAVES_4 + half;
		int32_t difference = ( v [ i ] - v [ 32 + i ] ) * WAVES_4 + half;
		int32_t low = v [ 16 + i ] * WAVES_2 + v [ 48 + i ] * WAVES_6;
		int32_t high = v [ 16 + i ] * WAVES_6 - v [ 48 + i ] * WAVES_2;
		int32_t e0 = sum + low;
		int32_t e1 = difference + high;
		int32_t e2 = difference - high;
		int32_t e3 = sum - low;
		int32_t o0 = v [ 8 + i ] * WAVES_1 + v [ 24 + i ] * WAVES_3 + v [ 40 + i ] * WAVES_5 + v [ 56 + i ] * WAVES_7;
		int32_t o1 = v [ 8 + i ] * WAVES_3 - v [ 24 + i ] * WAVES_7 - v [ 40 + i ] * WAVES_1 - v [ 56 + i ] * WAVES_5;
		int32_t o2 = v [ 8 + i ] * WAVES_5 - v [ 24 + i ] * WAVES_1 + v [ 40 + i ] * WAVES_7 + v [ 56 + i ] * WAVES_3;
		int32_t o3 = v [ 8 + i ] * WAVES_7 - v [ 24 + i ] * WAVES_5 + v [ 40 + i ] * WAVES_3 - v [ 56 + i ] * WAVES_1;

		v [ i ] = ( e0 + o0 ) >> shift;
		v [ 56 + i ] = ( e0 - o0 ) >> shift;
		v [ 8 + i ] = ( e1 + o1 ) >> shift;
		v [ 48 + i ] = ( e1 - o1 ) >> shift;
		v [ 16 + i ] = ( e2 + o2 ) >> shift;
		v [ 40 + i ] = ( e2 - o2 ) >> shift;
		v [ 24 + i ] = ( e3 + o3 ) >> shift;
		v [ 32 + i ] = ( e3 - o3 ) >> shift;

	}

}

void films::waves_turn ( int32_t* v ) {

	for ( int32_t y = 0; y < WAVES_SIDE; y++ )
		for ( int32_t x = y + 1; x < WAVES_SIDE; x++ )
			stock::swap ( v [ y * WAVES_SIDE + x ], v [ x * WAVES_SIDE + y ] );

}

void films::waves_steps ( int32_t plane, int32_t quality, int32_t* steps ) {

	int32_t kept = stock::clamp ( quality, 1, 100 );
	int32_t share = kept < 50 ? 5000 / kept : 200 - kept * 2;

	for ( int32_t y = 0; y < WAVES_SIDE; y++ ) {

		for ( int32_t x = 0; x < WAVES_SIDE; x++ ) {

			int32_t base = plane == 1 || plane == 2 ? 18 + 5 * ( x + y ) + x * x + y * y : 16 + 3 * ( x + y ) + ( x * x + y * y ) / 2;

			steps [ y * WAVES_SIDE + x ] = stock::clamp ( ( stock::min ( base, 120 ) * share + 50 ) / 100, 1, 255 );

		}

	}

}