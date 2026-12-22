#include "image/blocks/bc6/bc6.h"
#include "image/blocks/bc7/bc7.h"
#include "image/blocks/bits/bits.h"
#include "stock/memory/bytes/bytes.h"

image::bc6_layouts::bc6_layouts ( ) {

	const bc6_mode all [ BC6_MODES ] = {

		{ 0, 2, true, true, 10, { 5, 5, 5 }, "gy4 by4 bz4 rw0-9 gw0-9 bw0-9 rx0-4 gz4 gy0-3 gx0-4 bz0 gz0-3 bx0-4 bz1 by0-3 ry0-4 bz2 rz0-4 bz3" },
		{ 1, 2, true, true, 7, { 6, 6, 6 }, "gy5 gz4 gz5 rw0-6 bz0 bz1 by4 gw0-6 by5 bz2 gy4 bw0-6 bz3 bz5 bz4 rx0-5 gy0-3 gx0-5 gz0-3 bx0-5 by0-3 ry0-5 rz0-5" },
		{ 2, 5, true, true, 11, { 5, 4, 4 }, "rw0-9 gw0-9 bw0-9 rx0-4 rw10 gy0-3 gx0-3 gw10 bz0 gz0-3 bx0-3 bw10 bz1 by0-3 ry0-4 bz2 rz0-4 bz3" },
		{ 6, 5, true, true, 11, { 4, 5, 4 }, "rw0-9 gw0-9 bw0-9 rx0-3 rw10 gz4 gy0-3 gx0-4 gw10 gz0-3 bx0-3 bw10 bz1 by0-3 ry0-3 bz0 bz2 rz0-3 gy4 bz3" },
		{ 10, 5, true, true, 11, { 4, 4, 5 }, "rw0-9 gw0-9 bw0-9 rx0-3 rw10 by4 gy0-3 gx0-3 gw10 bz0 gz0-3 bx0-4 bw10 by0-3 ry0-3 bz1 bz2 rz0-3 bz4 bz3" },
		{ 14, 5, true, true, 9, { 5, 5, 5 }, "rw0-8 by4 gw0-8 gy4 bw0-8 bz4 rx0-4 gz4 gy0-3 gx0-4 bz0 gz0-3 bx0-4 bz1 by0-3 ry0-4 bz2 rz0-4 bz3" },
		{ 18, 5, true, true, 8, { 6, 5, 5 }, "rw0-7 gz4 by4 gw0-7 bz2 gy4 bw0-7 bz3 bz4 rx0-5 gy0-3 gx0-4 bz0 gz0-3 bx0-4 bz1 by0-3 ry0-5 rz0-5" },
		{ 22, 5, true, true, 8, { 5, 6, 5 }, "rw0-7 bz0 by4 gw0-7 gy5 gy4 bw0-7 gz5 bz4 rx0-4 gz4 gy0-3 gx0-5 gz0-3 bx0-4 bz1 by0-3 ry0-4 bz2 rz0-4 bz3" },
		{ 26, 5, true, true, 8, { 5, 5, 6 }, "rw0-7 bz1 by4 gw0-7 by5 gy4 bw0-7 bz5 bz4 rx0-4 gz4 gy0-3 gx0-4 bz0 gz0-3 bx0-5 by0-3 ry0-4 bz2 rz0-4 bz3" },
		{ 30, 5, true, false, 6, { 6, 6, 6 }, "rw0-5 gz4 bz0 bz1 by4 gw0-5 gy5 by5 bz2 gy4 bw0-5 gz5 bz3 bz5 bz4 rx0-5 gy0-3 gx0-5 gz0-3 bx0-5 by0-3 ry0-5 rz0-5" },
		{ 3, 5, false, false, 10, { 10, 10, 10 }, "rw0-9 gw0-9 bw0-9 rx0-9 gx0-9 bx0-9" },
		{ 7, 5, false, true, 11, { 9, 9, 9 }, "rw0-9 gw0-9 bw0-9 rx0-8 rw10 gx0-8 gw10 bx0-8 bw10" },
		{ 11, 5, false, true, 12, { 8, 8, 8 }, "rw0-9 gw0-9 bw0-9 rx0-7 rw11-10 gx0-7 gw11-10 bx0-7 bw11-10" },
		{ 15, 5, false, true, 16, { 4, 4, 4 }, "rw0-9 gw0-9 bw0-9 rx0-3 rw15-10 gx0-3 gw15-10 bx0-3 bw15-10" }

	};

	for ( int32_t i = 0; i < BC6_MODES; i++ ) {

		modes [ i ].mode = all [ i ];
		bc6_places ( modes [ i ] );

	}

}

void image::bc6_places ( bc6_layout& into ) {

	const char* at = into.mode.order;

	while ( *at ) {

		bc6_place place;
		int32_t range [ 2 ] = { };

		place.channel = at [ 0 ] == 'r' ? 0 : at [ 0 ] == 'g' ? 1 : 2;
		place.end = static_cast < uint8_t > ( at [ 1 ] - 'w' );
		at += 2;

		for ( int32_t side = 0; side < 2; side++ ) {

			if ( side == 1 && *at != '-' ) {

				range [ 1 ] = range [ 0 ];

				break;

			}

			at += side;

			while ( *at >= '0' && *at <= '9' )
				range [ side ] = range [ side ] * 10 + ( *at++ - '0' );

		}

		int32_t step = range [ 1 ] >= range [ 0 ] ? 1 : -1;

		for ( int32_t bit = range [ 0 ]; bit != range [ 1 ] + step; bit += step ) {

			place.bit = static_cast < uint8_t > ( bit );
			into.places [ into.count++ ] = place;

		}

		at += *at == ' ';

	}

}

int32_t image::bc6_extend ( int32_t value, int32_t bits ) {

	int32_t top = 1 << ( bits - 1 );

	return ( ( value & ( top * 2 - 1 ) ) ^ top ) - top;

}

int32_t image::bc6_widen ( int32_t value, int32_t bits, bool negatives ) {

	if ( bits >= ( negatives ? 16 : 15 ) || value == 0 )
		return value;

	if ( !negatives )
		return value == ( 1 << bits ) - 1 ? 0xffff : ( ( value << 16 ) + 0x8000 ) >> bits;

	int32_t size = value < 0 ? -value : value;
	int32_t wide = size >= ( 1 << ( bits - 1 ) ) - 1 ? 0x7fff : ( ( size << 15 ) + 0x4000 ) >> ( bits - 1 );

	return value < 0 ? -wide : wide;

}

uint16_t image::bc6_half ( int32_t value, bool negatives ) {

	if ( !negatives )
		return static_cast < uint16_t > ( ( value * 31 ) >> 6 );

	return static_cast < uint16_t > ( value < 0 ? 0x8000 | ( ( -value * 31 ) >> 5 ) : ( value * 31 ) >> 5 );

}

void image::bc6_block ( const uint8_t* block, const bc6_layouts& layouts, bool negatives, uint16_t* rgba ) {

	const bc6_layout* layout = nullptr;

	for ( const bc6_layout& one : layouts.modes )
		if ( ( block [ 0 ] & ( ( 1 << one.mode.code_bits ) - 1 ) ) == one.mode.code )
			layout = &one;

	stock::bytes_zero ( rgba, 16 * 4 * 2 );

	for ( int32_t i = 0; i < 16; i++ )
		rgba [ i * 4 + 3 ] = 0x3c00;

	if ( !layout )
		return;

	const bc6_mode& mode = layout->mode;
	block_bits bits ( block );
	int32_t ends [ 4 ] [ 3 ] = { };

	bits.take ( mode.code_bits );

	for ( int32_t i = 0; i < layout->count; i++ ) {

		const bc6_place& place = layout->places [ i ];

		ends [ place.end ] [ place.channel ] |= static_cast < int32_t > ( bits.take ( 1 ) << place.bit );

	}

	int32_t shape = static_cast < int32_t > ( bits.take ( mode.two ? 5 : 0 ) );
	int32_t subsets = mode.two ? 2 : 1;
	int32_t pick_bits = mode.two ? 3 : 4;

	for ( int32_t c = 0; c < 3; c++ ) {

		if ( negatives )
			ends [ 0 ] [ c ] = bc6_extend ( ends [ 0 ] [ c ], mode.base_bits );

		for ( int32_t e = 1; e < subsets * 2; e++ ) {

			if ( mode.moved )
				ends [ e ] [ c ] = ( bc6_extend ( ends [ e ] [ c ], mode.move_bits [ c ] ) + ends [ 0 ] [ c ] ) & ( ( 1 << mode.base_bits ) - 1 );

			if ( negatives )
				ends [ e ] [ c ] = bc6_extend ( ends [ e ] [ c ], mode.base_bits );

		}

		for ( int32_t e = 0; e < subsets * 2; e++ )
			ends [ e ] [ c ] = bc6_widen ( ends [ e ] [ c ], mode.base_bits, negatives );

	}

	for ( int32_t i = 0; i < 16; i++ ) {

		int32_t subset = bc7_subset ( subsets, shape, i );
		uint32_t pick = bits.take ( pick_bits - ( bc7_anchor ( subsets, shape, subset ) == i ) );
		int32_t weight = bc7_weight ( pick_bits, pick );

		for ( int32_t c = 0; c < 3; c++ )
			rgba [ i * 4 + c ] = bc6_half ( ( ends [ subset * 2 ] [ c ] * ( 64 - weight ) + ends [ subset * 2 + 1 ] [ c ] * weight + 32 ) >> 6, negatives );

	}

}