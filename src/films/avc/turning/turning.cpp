#include "films/avc/turning/turning.h"
#include "films/avc/beside/beside.h"
#include "films/avc/sets/sets.h"
#include "films/avc/tables/codes/codes.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

constexpr uint8_t films::avc_steps_4 [ 6 ] [ 3 ] = { { 10, 16, 13 }, { 11, 18, 14 }, { 13, 20, 16 }, { 14, 23, 18 }, { 16, 25, 20 }, { 18, 29, 23 } };

constexpr uint8_t films::avc_steps_8 [ 6 ] [ 6 ] = {

	{ 20, 18, 32, 19, 25, 24 },
	{ 22, 19, 35, 21, 28, 26 },
	{ 26, 23, 42, 24, 33, 31 },
	{ 28, 25, 45, 26, 35, 33 },
	{ 32, 28, 51, 30, 40, 38 },
	{ 36, 32, 58, 34, 46, 43 }

};

void films::avc_turns_make ( avc_decoder& of ) {

	avc_scales flat;
	avc_scales whole;
	avc_scales made;

	stock::bytes_fill ( &flat, AVC_FLAT_SCALE, sizeof ( flat ) );

	if ( of.now.listing.set )
		avc_listing_settle ( of.now.listing, nullptr, whole );
	else
		whole = flat;

	if ( of.look.listing.set )
		avc_listing_settle ( of.look.listing, of.now.listing.set ? &whole : nullptr, made );
	else
		made = whole;

	if ( of.turns.ready && stock::bytes_equal ( &made, &of.turns.made, sizeof ( made ) ) )
		return;

	of.turns.made = made;
	of.turns.ready = true;

	for ( int32_t list = 0; list < 6; list++ ) {

		for ( int32_t left = 0; left < 6; left++ ) {

			for ( int32_t i = 0; i < 16; i++ ) {

				int32_t at = avc_scan_4 [ i ];
				int32_t x = at & 3;
				int32_t y = at >> 2;
				int32_t which = ( x & 1 ) != ( y & 1 ) ? 2 : x & 1;

				of.turns.small [ list ] [ left ] [ at ] = made.small [ list ] [ i ] * avc_steps_4 [ left ] [ which ];

			}

			for ( int32_t i = 0; i < 64; i++ ) {

				int32_t at = avc_scan_8 [ i ];
				int32_t x = at & 7;
				int32_t y = at >> 3;
				int32_t which = 5;

				if ( ( x & 1 ) != 0 && ( y & 1 ) != 0 )
					which = 1;
				else if ( ( x & 3 ) == 0 && ( y & 3 ) == 0 )
					which = 0;
				else if ( ( x & 3 ) == 2 && ( y & 3 ) == 2 )
					which = 2;
				else if ( ( ( x & 3 ) == 0 && ( y & 1 ) != 0 ) || ( ( x & 1 ) != 0 && ( y & 3 ) == 0 ) )
					which = 3;
				else if ( ( x & 1 ) == 0 && ( y & 1 ) == 0 )
					which = 4;

				of.turns.wide [ list ] [ left ] [ at ] = made.wide [ list ] [ i ] * avc_steps_8 [ left ] [ which ];

			}

		}

	}

}

int32_t films::avc_scaled ( int32_t value, int32_t scale, int32_t shift, int32_t whole ) {

	int64_t made = static_cast < int64_t > ( value ) * scale;

	if ( shift >= whole )
		made *= 1ll << ( shift - whole );
	else
		made = ( made + ( 1ll << ( whole - 1 - shift ) ) ) >> ( whole - shift );

	return static_cast < int32_t > ( stock::clamp < int64_t > ( made, -AVC_VALUE_MOST, AVC_VALUE_MOST ) );

}

void films::avc_scale_small ( int32_t* values, const int32_t* scales, int32_t quant, int32_t from ) {

	for ( int32_t i = from; i < 16; i++ )
		if ( values [ i ] != 0 )
			values [ i ] = avc_scaled ( values [ i ], scales [ i ], quant / 6, 4 );

}

void films::avc_scale_wide ( int32_t* values, const int32_t* scales, int32_t quant ) {

	for ( int32_t i = 0; i < 64; i++ )
		if ( values [ i ] != 0 )
			values [ i ] = avc_scaled ( values [ i ], scales [ i ], quant / 6, 6 );

}

void films::avc_middles_luma ( int32_t* values, int32_t scale, int32_t quant ) {

	int64_t room [ 16 ];

	for ( int32_t i = 0; i < 16; i++ )
		room [ i ] = values [ avc_block_at ( i & 3, i >> 2 ) * 16 ];

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		int32_t step = pass == 0 ? 1 : 4;

		for ( int32_t i = 0; i < 4; i++ ) {

			int64_t* at = room + i * ( 5 - step );
			int64_t a = at [ 0 ] + at [ step ];
			int64_t b = at [ 0 ] - at [ step ];
			int64_t c = at [ step * 2 ] + at [ step * 3 ];
			int64_t d = at [ step * 2 ] - at [ step * 3 ];

			at [ 0 ] = a + c;
			at [ step ] = a - c;
			at [ step * 2 ] = b - d;
			at [ step * 3 ] = b + d;

		}

	}

	for ( int32_t i = 0; i < 16; i++ )
		values [ avc_block_at ( i & 3, i >> 2 ) * 16 ] = avc_scaled ( static_cast < int32_t > ( stock::clamp < int64_t > ( room [ i ], LATHE_INT32_LEAST, LATHE_INT32_MOST ) ), scale, quant / 6, 6 );

}

void films::avc_middles_small ( int32_t* values, int32_t scale, int32_t quant ) {

	int64_t a = values [ 0 ];
	int64_t b = values [ 16 ];
	int64_t c = values [ 32 ];
	int64_t d = values [ 48 ];
	const int64_t made [ 4 ] = { a + b + c + d, a - b + c - d, a + b - c - d, a - b - c + d };

	for ( int32_t i = 0; i < 4; i++ ) {

		int64_t whole = ( made [ i ] * scale * ( 1ll << ( quant / 6 ) ) ) >> 5;

		values [ i * 16 ] = static_cast < int32_t > ( stock::clamp < int64_t > ( whole, -AVC_VALUE_MOST, AVC_VALUE_MOST ) );

	}

}

void films::avc_middles_tall ( int32_t* values, int32_t scale, int32_t quant ) {

	int64_t room [ 8 ];

	for ( int32_t x = 0; x < 2; x++ ) {

		int64_t a = values [ x * 16 ];
		int64_t b = values [ ( 2 + x ) * 16 ];
		int64_t c = values [ ( 4 + x ) * 16 ];
		int64_t d = values [ ( 6 + x ) * 16 ];

		room [ x ] = a + b + c + d;
		room [ 2 + x ] = a + b - c - d;
		room [ 4 + x ] = a - b - c + d;
		room [ 6 + x ] = a - b + c - d;

	}

	for ( int32_t i = 0; i < 8; i++ ) {

		int64_t made = i & 1 ? room [ i - 1 ] - room [ i ] : room [ i ] + room [ i + 1 ];

		values [ i * 16 ] = avc_scaled ( static_cast < int32_t > ( stock::clamp < int64_t > ( made, LATHE_INT32_LEAST, LATHE_INT32_MOST ) ), scale, quant / 6, 6 );

	}

}

void films::avc_turn_small ( int32_t* values ) {

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		int32_t step = pass == 0 ? 1 : 4;

		for ( int32_t i = 0; i < 4; i++ ) {

			int32_t* at = values + i * ( 5 - step );
			int32_t a = at [ 0 ] + at [ step * 2 ];
			int32_t b = at [ 0 ] - at [ step * 2 ];
			int32_t c = ( at [ step ] >> 1 ) - at [ step * 3 ];
			int32_t d = at [ step ] + ( at [ step * 3 ] >> 1 );

			at [ 0 ] = a + d;
			at [ step ] = b + c;
			at [ step * 2 ] = b - c;
			at [ step * 3 ] = a - d;

		}

	}

	for ( int32_t i = 0; i < 16; i++ )
		values [ i ] = ( values [ i ] + 32 ) >> 6;

}

void films::avc_turn_wide_line ( int32_t* at, int32_t step ) {

	int32_t v0 = at [ 0 ];
	int32_t v1 = at [ step ];
	int32_t v2 = at [ step * 2 ];
	int32_t v3 = at [ step * 3 ];
	int32_t v4 = at [ step * 4 ];
	int32_t v5 = at [ step * 5 ];
	int32_t v6 = at [ step * 6 ];
	int32_t v7 = at [ step * 7 ];
	int32_t a0 = v0 + v4;
	int32_t a1 = v5 - v3 - v7 - ( v7 >> 1 );
	int32_t a2 = v0 - v4;
	int32_t a3 = v1 + v7 - v3 - ( v3 >> 1 );
	int32_t a4 = ( v2 >> 1 ) - v6;
	int32_t a5 = v7 - v1 + v5 + ( v5 >> 1 );
	int32_t a6 = v2 + ( v6 >> 1 );
	int32_t a7 = v3 + v5 + v1 + ( v1 >> 1 );
	int32_t b0 = a0 + a6;
	int32_t b1 = a1 + ( a7 >> 2 );
	int32_t b2 = a2 + a4;
	int32_t b3 = a3 + ( a5 >> 2 );
	int32_t b4 = a2 - a4;
	int32_t b5 = ( a3 >> 2 ) - a5;
	int32_t b6 = a0 - a6;
	int32_t b7 = a7 - ( a1 >> 2 );

	at [ 0 ] = b0 + b7;
	at [ step ] = b2 + b5;
	at [ step * 2 ] = b4 + b3;
	at [ step * 3 ] = b6 + b1;
	at [ step * 4 ] = b6 - b1;
	at [ step * 5 ] = b4 - b3;
	at [ step * 6 ] = b2 - b5;
	at [ step * 7 ] = b0 - b7;

}

void films::avc_turn_wide ( int32_t* values ) {

	for ( int32_t i = 0; i < 8; i++ )
		avc_turn_wide_line ( values + i * 8, 1 );

	for ( int32_t i = 0; i < 8; i++ )
		avc_turn_wide_line ( values + i, 8 );

	for ( int32_t i = 0; i < 64; i++ )
		values [ i ] = ( values [ i ] + 32 ) >> 6;

}

void films::avc_values_add ( uint16_t* to, int32_t stride, const int32_t* values, int32_t side, int32_t most ) {

	for ( int32_t y = 0; y < side; y++ )
		for ( int32_t x = 0; x < side; x++ )
			to [ y * stride + x ] = static_cast < uint16_t > ( stock::clamp ( to [ y * stride + x ] + values [ y * side + x ], 0, most ) );

}