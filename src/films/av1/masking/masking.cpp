#include "films/av1/masking/masking.h"
#include "films/av1/tables/filters/filters.h"
#include "films/av1/tables/shapes/shapes.h"
#include "stock/essentials/basics/basics.h"

int32_t films::av1_wedge_slanted ( int32_t row, int32_t col ) {

	int32_t at = stock::clamp ( col - 16 + ( ( row + 1 ) >> 1 ), 0, AV1_WEDGE_SIDE - 1 );

	return row & 1 ? av1_wedge_odd [ at ] : av1_wedge_even [ at ];

}

int32_t films::av1_wedge_at ( int32_t way, int32_t row, int32_t col ) {

	switch ( way ) {

		case 0:
			return av1_wedge_upright [ row ];

		case 1:
			return av1_wedge_upright [ col ];

		case 2:
			return av1_wedge_slanted ( col, row );

		case 3:
			return av1_wedge_slanted ( row, col );

		case 4:
			return AV1_MASK_WHOLE - av1_wedge_slanted ( row, AV1_WEDGE_SIDE - 1 - col );

		default:
			return AV1_MASK_WHOLE - av1_wedge_slanted ( col, AV1_WEDGE_SIDE - 1 - row );

	}

}

void films::av1_mask_wedge ( av1_tile& tile ) {

	const uint8_t ( &book ) [ 3 ] = av1_wedge_book [ tile.high > tile.wide ? 0 : tile.high < tile.wide ? 1 : 2 ] [ tile.wedge ];
	int32_t wide = tile.wide * 4;
	int32_t high = tile.high * 4;
	int32_t left = AV1_WEDGE_SIDE / 2 - ( ( book [ 1 ] * wide ) >> 3 );
	int32_t top = AV1_WEDGE_SIDE / 2 - ( ( book [ 2 ] * high ) >> 3 );
	int32_t sum = 0;

	for ( int32_t i = 0; i < wide; i++ )
		sum += av1_wedge_at ( book [ 0 ], top, left + i );

	for ( int32_t i = 1; i < high; i++ )
		sum += av1_wedge_at ( book [ 0 ], top + i, left );

	bool turned = ( sum + ( wide + high - 1 ) / 2 ) / ( wide + high - 1 ) < AV1_MASK_WHOLE / 2;
	bool plain = turned == ( tile.wedge_sign != 0 );

	for ( int32_t y = 0; y < high; y++ )
		for ( int32_t x = 0; x < wide; x++ ) {

			int32_t value = av1_wedge_at ( book [ 0 ], top + y, left + x );

			tile.mask [ y * AV1_SQUARE + x ] = static_cast < uint8_t > ( plain ? value : AV1_MASK_WHOLE - value );

		}

}

void films::av1_mask_apart ( av1_tile& tile, int32_t wide, int32_t high, int32_t depth ) {

	int32_t shift = depth - 8 + ( depth == 12 ? 2 : 4 );
	int32_t half = 1 << ( shift - 1 );

	for ( int32_t y = 0; y < high; y++ ) {

		const int16_t* first = tile.guesses [ 0 ] + y * AV1_SQUARE;
		const int16_t* second = tile.guesses [ 1 ] + y * AV1_SQUARE;
		uint8_t* to = tile.mask + y * AV1_SQUARE;

		for ( int32_t x = 0; x < wide; x++ ) {

			int32_t far = first [ x ] - second [ x ];
			int32_t value = 38 + ( ( ( ( far < 0 ? -far : far ) + half ) >> shift ) >> 4 );

			value = value > AV1_MASK_WHOLE ? AV1_MASK_WHOLE : value;
			to [ x ] = static_cast < uint8_t > ( tile.mask_sign ? AV1_MASK_WHOLE - value : value );

		}

	}

}

void films::av1_mask_still ( av1_tile& tile, int32_t wide, int32_t high ) {

	int32_t scale = AV1_SQUARE / stock::max ( wide, high );

	for ( int32_t y = 0; y < high; y++ )
		for ( int32_t x = 0; x < wide; x++ ) {

			int32_t at = tile.blend_mode == 1 ? y : tile.blend_mode == 2 ? x : stock::min ( x, y );

			tile.mask [ y * AV1_SQUARE + x ] = tile.blend_mode == 0 ? 32 : av1_blend_fades [ at * scale ];

		}

}

int32_t films::av1_mask_read ( const uint8_t* mask, int32_t x, int32_t y, int32_t across, int32_t down ) {

	const uint8_t* at = mask + ( y << down ) * AV1_SQUARE + ( x << across );
	int32_t sum = at [ 0 ];

	if ( across )
		sum += at [ 1 ];

	if ( down )
		sum += at [ AV1_SQUARE ] + ( across ? at [ AV1_SQUARE + 1 ] : 0 );

	int32_t shift = across + down;

	return shift ? ( sum + ( 1 << ( shift - 1 ) ) ) >> shift : sum;

}