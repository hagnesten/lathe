#include "image/blocks/bc7/bc7.h"
#include "image/blocks/bits/bits.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

int32_t image::bc7_subset ( int32_t subsets, int32_t shape, int32_t texel ) {

	constexpr uint16_t twos [ BC7_SHAPES ] = {

		0xcccc, 0x8888, 0xeeee, 0xecc8, 0xc880, 0xfeec, 0xfec8, 0xec80,
		0xc800, 0xffec, 0xfe80, 0xe800, 0xffe8, 0xff00, 0xfff0, 0xf000,
		0xf710, 0x008e, 0x7100, 0x08ce, 0x008c, 0x7310, 0x3100, 0x8cce,
		0x088c, 0x3110, 0x6666, 0x366c, 0x17e8, 0x0ff0, 0x718e, 0x399c,
		0xaaaa, 0xf0f0, 0x5a5a, 0x33cc, 0x3c3c, 0x55aa, 0x9696, 0xa55a,
		0x73ce, 0x13c8, 0x324c, 0x3bdc, 0x6996, 0xc33c, 0x9966, 0x0660,
		0x0272, 0x04e4, 0x4e40, 0x2720, 0xc936, 0x936c, 0x39c6, 0x639c,
		0x9336, 0x9cc6, 0x817e, 0xe718, 0xccf0, 0x0fcc, 0x7744, 0xee22

	};
	constexpr uint32_t threes [ BC7_SHAPES ] = {

		0xaa685050u, 0x6a5a5040u, 0x5a5a4200u, 0x5450a0a8u, 0xa5a50000u, 0xa0a05050u, 0x5555a0a0u, 0x5a5a5050u,
		0xaa550000u, 0xaa555500u, 0xaaaa5500u, 0x90909090u, 0x94949494u, 0xa4a4a4a4u, 0xa9a59450u, 0x2a0a4250u,
		0xa5945040u, 0x0a425054u, 0xa5a5a500u, 0x55a0a0a0u, 0xa8a85454u, 0x6a6a4040u, 0xa4a45000u, 0x1a1a0500u,
		0x0050a4a4u, 0xaaa59090u, 0x14696914u, 0x69691400u, 0xa08585a0u, 0xaa821414u, 0x50a4a450u, 0x6a5a0200u,
		0xa9a58000u, 0x5090a0a8u, 0xa8a09050u, 0x24242424u, 0x00aa5500u, 0x24924924u, 0x24499224u, 0x50a50a50u,
		0x500aa550u, 0xaaaa4444u, 0x66660000u, 0xa5a0a5a0u, 0x50a050a0u, 0x69286928u, 0x44aaaa44u, 0x66666600u,
		0xaa444444u, 0x54a854a8u, 0x95809580u, 0x96969600u, 0xa85454a8u, 0x80959580u, 0xaa141414u, 0x96960000u,
		0xaaaa1414u, 0xa05050a0u, 0xa0a5a5a0u, 0x96000000u, 0x40804080u, 0xa9a8a9a8u, 0xaaaaaa44u, 0x2a4a5254u

	};

	if ( subsets == 1 )
		return 0;

	return subsets == 2 ? ( twos [ shape ] >> texel ) & 1 : static_cast < int32_t > ( ( threes [ shape ] >> ( texel * 2 ) ) & 3 );

}

int32_t image::bc7_anchor ( int32_t subsets, int32_t shape, int32_t subset ) {

	constexpr uint8_t second_of_two [ BC7_SHAPES ] = {

		15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
		15, 2, 8, 2, 2, 8, 8, 15, 2, 8, 2, 2, 8, 8, 2, 2,
		15, 15, 6, 8, 2, 8, 15, 15, 2, 8, 2, 2, 2, 15, 15, 6,
		6, 2, 6, 8, 15, 15, 2, 2, 15, 15, 15, 15, 15, 2, 2, 15

	};
	constexpr uint8_t second_of_three [ BC7_SHAPES ] = {

		3, 3, 15, 15, 8, 3, 15, 15, 8, 8, 6, 6, 6, 5, 3, 3,
		3, 3, 8, 15, 3, 3, 6, 10, 5, 8, 8, 6, 8, 5, 15, 15,
		8, 15, 3, 5, 6, 10, 8, 15, 15, 3, 15, 5, 15, 15, 15, 15,
		3, 15, 5, 5, 5, 8, 5, 10, 5, 10, 8, 13, 15, 12, 3, 3

	};
	constexpr uint8_t third [ BC7_SHAPES ] = {

		15, 8, 8, 3, 15, 15, 3, 8, 15, 15, 15, 15, 15, 15, 15, 8,
		15, 8, 15, 3, 15, 8, 15, 8, 3, 15, 6, 10, 15, 15, 10, 8,
		15, 3, 15, 10, 10, 8, 9, 10, 6, 15, 8, 15, 3, 6, 6, 8,
		15, 3, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 3, 15, 15, 8

	};

	if ( subset == 0 )
		return 0;

	if ( subsets == 2 )
		return second_of_two [ shape ];

	return subset == 1 ? second_of_three [ shape ] : third [ shape ];

}
int32_t image::bc7_weight ( int32_t bits, uint32_t pick ) {

	constexpr uint8_t weights [ 3 ] [ 16 ] = {

		{ 0, 21, 43, 64 },
		{ 0, 9, 18, 27, 37, 46, 55, 64 },
		{ 0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64 }

	};

	return weights [ bits - 2 ] [ pick ];

}

void image::bc7_block ( const uint8_t* block, uint16_t* rgba ) {

	constexpr bc7_mode modes [ BC7_MODES ] = {

		{ 3, 4, 0, 0, 4, 0, 1, 0, 3, 0 },
		{ 2, 6, 0, 0, 6, 0, 0, 1, 3, 0 },
		{ 3, 6, 0, 0, 5, 0, 0, 0, 2, 0 },
		{ 2, 6, 0, 0, 7, 0, 1, 0, 2, 0 },
		{ 1, 0, 2, 1, 5, 6, 0, 0, 2, 3 },
		{ 1, 0, 2, 0, 7, 8, 0, 0, 2, 2 },
		{ 1, 0, 0, 0, 7, 7, 1, 0, 4, 0 },
		{ 2, 6, 0, 0, 5, 5, 1, 0, 2, 0 }

	};

	stock::bytes_zero ( rgba, 16 * 4 * 2 );

	if ( block [ 0 ] == 0 )
		return;

	int32_t which = __builtin_ctz ( block [ 0 ] );
	const bc7_mode& mode = modes [ which ];
	block_bits bits ( block );

	bits.take ( which + 1 );

	int32_t shape = static_cast < int32_t > ( bits.take ( mode.shape_bits ) );
	uint32_t swap = bits.take ( mode.swap_bits );
	bool choice = bits.take ( mode.choice_bits ) != 0;
	uint32_t ends [ 6 ] [ 4 ];
	int32_t end_count = mode.subsets * 2;

	for ( int32_t c = 0; c < 4; c++ )
		for ( int32_t e = 0; e < end_count; e++ )
			ends [ e ] [ c ] = bits.take ( c < 3 ? mode.color_bits : mode.alpha_bits );

	uint32_t low_bits [ 6 ] = { };

	for ( int32_t e = 0; e < end_count; e++ )
		low_bits [ e ] = mode.shared_low_bits && ( e & 1 ) ? low_bits [ e - 1 ] : bits.take ( mode.own_low_bits + mode.shared_low_bits );

	int32_t extra = mode.own_low_bits + mode.shared_low_bits;

	for ( int32_t e = 0; e < end_count; e++ )
		for ( int32_t c = 0; c < 4; c++ ) {

			int32_t wide = ( c < 3 ? mode.color_bits : mode.alpha_bits ) + extra;
			uint32_t value = ( ( ends [ e ] [ c ] << extra ) | low_bits [ e ] ) << ( 8 - wide );

			ends [ e ] [ c ] = c == 3 && mode.alpha_bits == 0 ? 255 : value | ( value >> wide );

		}

	uint32_t picks [ 2 ] [ 16 ] = { };

	for ( int32_t i = 0; i < 16; i++ )
		picks [ 0 ] [ i ] = bits.take ( mode.pick_bits - ( bc7_anchor ( mode.subsets, shape, bc7_subset ( mode.subsets, shape, i ) ) == i ) );

	for ( int32_t i = 0; i < 16 && mode.second_bits; i++ )
		picks [ 1 ] [ i ] = bits.take ( mode.second_bits - ( i == 0 ) );

	int32_t widths [ 2 ] = { mode.pick_bits, mode.second_bits };
	int32_t color_set = choice ? 1 : 0;
	int32_t alpha_set = mode.second_bits && !choice ? 1 : 0;

	for ( int32_t i = 0; i < 16; i++ ) {

		int32_t first = bc7_subset ( mode.subsets, shape, i ) * 2;
		uint16_t* out = rgba + i * 4;

		for ( int32_t c = 0; c < 4; c++ ) {

			int32_t set = c < 3 ? color_set : alpha_set;
			uint32_t weight = static_cast < uint32_t > ( bc7_weight ( widths [ set ], picks [ set ] [ i ] ) );

			out [ c ] = static_cast < uint16_t > ( ( ends [ first ] [ c ] * ( 64 - weight ) + ends [ first + 1 ] [ c ] * weight + 32 ) >> 6 );

		}

		if ( swap )
			stock::swap ( out [ 3 ], out [ swap - 1 ] );

	}

}