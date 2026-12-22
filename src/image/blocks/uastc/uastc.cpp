#include "image/blocks/uastc/uastc.h"
#include "image/blocks/astc/texels/texels.h"

int32_t image::uastc_mode_of ( uint32_t bits ) {

	constexpr uint8_t codes [ UASTC_MODES ] [ 2 ] = { { 0x01, 4 }, { 0x35, 6 }, { 0x1d, 5 }, { 0x03, 5 }, { 0x13, 5 }, { 0x0b, 5 }, { 0x1b, 5 }, { 0x07, 5 }, { 0x17, 5 }, { 0x0f, 5 }, { 0x02, 3 }, { 0x00, 2 }, { 0x06, 3 }, { 0x1f, 5 }, { 0x0d, 5 }, { 0x05, 7 }, { 0x15, 6 }, { 0x25, 6 }, { 0x09, 4 } };

	for ( int32_t i = 0; i < UASTC_MODES; i++ )
		if ( ( bits & ( ( 1u << codes [ i ] [ 1 ] ) - 1u ) ) == codes [ i ] [ 0 ] )
			return i;

	return -1;

}

int32_t image::uastc_seed ( uastc_shapes shapes, uint32_t pattern ) {

	constexpr uint16_t pairs [ UASTC_PAIRS ] = { 28, 20, 16, 29, 91, 9, 107, 72, 149, 204, 50, 114, 496, 17, 78, 39, 252, 828, 43, 156, 116, 210, 476, 273, 684, 359, 246, 195, 694, 524 };
	constexpr uint16_t triples [ UASTC_TRIPLES ] = { 260, 74, 32, 156, 183, 15, 745, 0, 335, 902, 254 };
	constexpr uint16_t loose [ UASTC_LOOSE_PAIRS ] = { 36, 48, 61, 137, 161, 183, 226, 281, 302, 307, 479, 495, 593, 594, 605, 799, 812, 988, 993 };

	if ( shapes == uastc_shapes::PAIRS )
		return pattern < UASTC_PAIRS ? pairs [ pattern ] : -1;

	if ( shapes == uastc_shapes::TRIPLES )
		return pattern < UASTC_TRIPLES ? triples [ pattern ] : -1;

	return pattern < UASTC_LOOSE_PAIRS ? loose [ pattern ] : -1;

}

void image::uastc_anchors ( const uint8_t subsets [ 16 ], int32_t anchors [ 3 ] ) {

	for ( int32_t i = 15; i >= 0; i-- )
		anchors [ subsets [ i ] ] = i;

}

void image::uastc_ends ( block_bits& bits, const astc_range& range, int32_t count, uint8_t* out ) {

	constexpr uint8_t trit_bits [ 6 ] = { 0, 2, 4, 5, 7, 8 };
	constexpr uint8_t quint_bits [ 4 ] = { 0, 3, 5, 7 };
	uint8_t digits [ UASTC_ENDS_MOST ] = { };
	uint32_t base = range.trits ? 3 : 5;
	int32_t group = range.trits ? 5 : 3;

	for ( int32_t from = 0; ( range.trits || range.quints ) && from < count; from += group ) {

		int32_t held = count - from < group ? count - from : group;
		uint32_t packed = bits.take ( range.trits ? trit_bits [ held ] : quint_bits [ held ] );

		for ( int32_t i = 0; i < held; i++, packed /= base )
			digits [ from + i ] = static_cast < uint8_t > ( packed % base );

	}

	for ( int32_t i = 0; i < count; i++ )
		out [ i ] = astc_color_widen ( range, static_cast < uint8_t > ( digits [ i ] << range.bits | bits.take ( range.bits ) ) );

}

bool image::uastc_read ( const uint8_t* block, uint16_t* rgba ) {

	constexpr astc_range whole = { 8, false, false };
	constexpr uastc_mode modes [ UASTC_MODES ] = {
		{ .length = 4, .hints = 15, .weight = 4, .values = 6, .range = { 6, true, false } },
		{ .length = 6, .hints = 15, .weight = 2, .values = 6, .range = whole },
		{ .length = 5, .hints = 15, .shapes = uastc_shapes::PAIRS, .weight = 3, .values = 6, .range = { 4, false, false } },
		{ .length = 5, .hints = 15, .shapes = uastc_shapes::TRIPLES, .weight = 2, .values = 6, .range = { 2, true, false } },
		{ .length = 5, .hints = 15, .shapes = uastc_shapes::PAIRS, .weight = 2, .values = 6, .range = { 3, false, true } },
		{ .length = 5, .hints = 15, .weight = 3, .values = 6, .range = whole },
		{ .length = 5, .hints = 15, .planes = 2, .weight = 2, .values = 6, .range = { 5, false, true } },
		{ .length = 5, .hints = 15, .shapes = uastc_shapes::LOOSE_PAIRS, .weight = 2, .values = 6, .range = { 3, false, true } },
		{ .length = 5 },
		{ .length = 5, .hints = 23, .shapes = uastc_shapes::PAIRS, .weight = 2, .values = 8, .range = { 4, false, false } },
		{ .length = 3, .hints = 17, .weight = 4, .values = 8, .range = { 4, true, false } },
		{ .length = 2, .hints = 17, .planes = 2, .weight = 2, .values = 8, .range = { 4, true, false } },
		{ .length = 3, .hints = 17, .weight = 3, .values = 8, .range = { 6, true, false } },
		{ .length = 5, .hints = 23, .planes = 2, .weight = 1, .values = 8, .range = whole },
		{ .length = 5, .hints = 23, .weight = 2, .values = 8, .range = whole },
		{ .length = 7, .hints = 23, .weight = 4, .values = 4, .range = whole },
		{ .length = 6, .hints = 23, .shapes = uastc_shapes::PAIRS, .weight = 2, .values = 4, .range = whole },
		{ .length = 6, .hints = 23, .planes = 2, .weight = 2, .values = 4, .range = whole },
		{ .length = 4, .hints = 15, .weight = 5, .values = 6, .range = { 5, false, false } }
	};
	block_bits bits ( block );
	int32_t number = uastc_mode_of ( block [ 0 ] );
	int32_t subsets = 1;
	int32_t second_channel = -1;
	int32_t anchors [ 3 ] = { };
	uint8_t subset_of [ 16 ] = { };
	uint8_t values [ UASTC_ENDS_MOST ];

	if ( number < 0 )
		return false;

	const uastc_mode& mode = modes [ number ];

	bits.take ( mode.length );

	if ( number == UASTC_SOLID ) {

		for ( int32_t c = 0; c < 4; c++ )
			rgba [ c ] = static_cast < uint16_t > ( bits.take ( 8 ) );

		for ( int32_t i = 4; i < 64; i++ )
			rgba [ i ] = rgba [ i & 3 ];

		return true;

	}

	bits.take ( mode.hints );

	if ( mode.shapes != uastc_shapes::NONE ) {

		int32_t seed = uastc_seed ( mode.shapes, bits.take ( mode.shapes == uastc_shapes::TRIPLES ? 4 : 5 ) );

		if ( seed < 0 )
			return false;

		subsets = mode.shapes == uastc_shapes::TRIPLES ? 3 : 2;

		for ( int32_t i = 0; i < 16; i++ )
			subset_of [ i ] = static_cast < uint8_t > ( astc_part ( seed, i & 3, i >> 2, subsets, true ) );

		uastc_anchors ( subset_of, anchors );

	}

	if ( mode.planes == 2 )
		second_channel = mode.values == 4 ? 3 : static_cast < int32_t > ( bits.take ( 2 ) );

	uastc_ends ( bits, mode.range, mode.values * subsets, values );

	for ( int32_t i = 0; i < 16; i++ ) {

		const uint8_t* ends = values + subset_of [ i ] * mode.values;
		int32_t weights [ 2 ];

		for ( int32_t p = 0; p < mode.planes; p++ )
			weights [ p ] = astc_weight_widen ( { mode.weight, false, false }, static_cast < uint8_t > ( bits.take ( mode.weight - ( anchors [ subset_of [ i ] ] == i ? 1 : 0 ) ) ) );

		for ( int32_t c = 0; c < 4; c++ ) {

			int32_t pair = mode.values == 4 ? ( c == 3 ? 1 : 0 ) : c;
			int32_t weight = weights [ c == second_channel ? 1 : 0 ];

			rgba [ i * 4 + c ] = pair * 2 >= mode.values ? 255 : static_cast < uint16_t > ( ( ends [ pair * 2 ] * 257 * ( 64 - weight ) + ends [ pair * 2 + 1 ] * 257 * weight + 32 ) >> 14 );

		}

	}

	return true;

}

void image::uastc_block ( const uint8_t* block, uint16_t* rgba ) {

	if ( uastc_read ( block, rgba ) )
		return;

	for ( int32_t i = 0; i < 64; i++ )
		rgba [ i ] = ( i & 3 ) == 1 ? 0 : 255;

}