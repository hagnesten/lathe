#include "image/blocks/etc/etc.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"

uint16_t image::etc_limit ( int32_t value ) {

	return static_cast < uint16_t > ( stock::clamp ( value, 0, 255 ) );

}

int32_t image::etc_widen ( int32_t value, int32_t bits ) {

	return ( value << ( 8 - bits ) ) | ( value >> ( bits * 2 - 8 ) );

}

void image::etc_planar ( const uint8_t* block, uint16_t* rgba ) {

	uint64_t bits = stock::read_be64 ( block );
	int32_t red = static_cast < int32_t > ( ( bits >> 57 ) & 63 );
	int32_t green = static_cast < int32_t > ( ( ( bits >> 50 ) & 64 ) | ( ( bits >> 49 ) & 63 ) );
	int32_t blue = static_cast < int32_t > ( ( ( bits >> 43 ) & 32 ) | ( ( bits >> 40 ) & 24 ) | ( ( bits >> 39 ) & 7 ) );
	int32_t red_right = static_cast < int32_t > ( ( ( bits >> 33 ) & 62 ) | ( ( bits >> 32 ) & 1 ) );
	int32_t low = static_cast < int32_t > ( bits & 0xffffffff );
	const int32_t corners [ 3 ] [ 3 ] = {

		{ etc_widen ( red, 6 ), etc_widen ( green, 7 ), etc_widen ( blue, 6 ) },
		{ etc_widen ( red_right, 6 ), etc_widen ( ( low >> 25 ) & 127, 7 ), etc_widen ( ( low >> 19 ) & 63, 6 ) },
		{ etc_widen ( ( low >> 13 ) & 63, 6 ), etc_widen ( ( low >> 6 ) & 127, 7 ), etc_widen ( low & 63, 6 ) }

	};

	for ( int32_t y = 0; y < 4; y++ )
		for ( int32_t x = 0; x < 4; x++ )
			for ( int32_t c = 0; c < 3; c++ )
				rgba [ ( y * 4 + x ) * 4 + c ] = etc_limit ( ( x * ( corners [ 1 ] [ c ] - corners [ 0 ] [ c ] ) + y * ( corners [ 2 ] [ c ] - corners [ 0 ] [ c ] ) + 4 * corners [ 0 ] [ c ] + 2 ) >> 2 );

}

void image::etc_four_colors ( const uint8_t* block, bool second, bool solid, uint16_t* rgba ) {

	constexpr int32_t distances [ 8 ] = { 3, 6, 11, 16, 23, 32, 41, 64 };
	uint32_t high = stock::read_be32 ( block );
	uint32_t picks = stock::read_be32 ( block + 4 );
	uint32_t first;
	uint32_t other;
	uint32_t distance;

	if ( second ) {

		first = ( ( high >> 19 ) & 0xf00 ) | ( ( high >> 19 ) & 0xe0 ) | ( ( high >> 16 ) & 0x10 ) | ( ( high >> 16 ) & 8 ) | ( ( high >> 15 ) & 7 );
		other = ( high >> 3 ) & 0xfff;
		distance = ( high & 4 ) | ( ( high & 1 ) << 1 ) | ( first >= other );

	} else {

		first = ( ( high >> 17 ) & 0xc00 ) | ( ( high >> 16 ) & 0x3ff );
		other = ( high >> 4 ) & 0xfff;
		distance = ( ( high >> 1 ) & 6 ) | ( high & 1 );

	}

	int32_t move = distances [ distance ];
	uint16_t colors [ 4 ] [ 3 ];

	for ( int32_t c = 0; c < 3; c++ ) {

		int32_t a = static_cast < int32_t > ( ( first >> ( 8 - c * 4 ) ) & 15 ) * 17;
		int32_t b = static_cast < int32_t > ( ( other >> ( 8 - c * 4 ) ) & 15 ) * 17;

		colors [ 0 ] [ c ] = etc_limit ( second ? a + move : a );
		colors [ 1 ] [ c ] = etc_limit ( second ? a - move : b + move );
		colors [ 2 ] [ c ] = etc_limit ( second ? b + move : b );
		colors [ 3 ] [ c ] = etc_limit ( b - move );

	}

	for ( int32_t i = 0; i < 16; i++ ) {

		uint32_t pick = ( ( picks >> ( 15 + i ) ) & 2 ) | ( ( picks >> i ) & 1 );
		uint16_t* out = rgba + ( ( i & 3 ) * 4 + ( i >> 2 ) ) * 4;
		bool hole = !solid && pick == 2;

		for ( int32_t c = 0; c < 3; c++ )
			out [ c ] = hole ? 0 : colors [ pick ] [ c ];

		out [ 3 ] = hole ? 0 : 255;

	}

}

void image::etc_colors ( const uint8_t* block, bool holes, uint16_t* rgba ) {

	constexpr int32_t moves [ 8 ] [ 2 ] = { { 2, 8 }, { 5, 17 }, { 9, 29 }, { 13, 42 }, { 18, 60 }, { 24, 80 }, { 33, 106 }, { 47, 183 } };
	uint32_t picks = stock::read_be32 ( block + 4 );
	bool flag = ( block [ 3 ] & 2 ) != 0;
	bool flip = ( block [ 3 ] & 1 ) != 0;
	bool solid = !holes || flag;
	int32_t bases [ 2 ] [ 3 ];

	for ( int32_t i = 0; i < 16; i++ )
		rgba [ i * 4 + 3 ] = 255;

	for ( int32_t c = 0; c < 3; c++ ) {

		int32_t base = block [ c ] >> 3;
		int32_t moved = base + ( ( ( block [ c ] & 7 ) ^ 4 ) - 4 );

		if ( !holes && !flag ) {

			bases [ 0 ] [ c ] = ( block [ c ] >> 4 ) * 17;
			bases [ 1 ] [ c ] = ( block [ c ] & 15 ) * 17;

			continue;

		}

		if ( moved < 0 || moved > 31 )
			return c == 2 ? etc_planar ( block, rgba ) : etc_four_colors ( block, c == 1, solid, rgba );

		bases [ 0 ] [ c ] = etc_widen ( base, 5 );
		bases [ 1 ] [ c ] = etc_widen ( moved, 5 );

	}

	for ( int32_t i = 0; i < 16; i++ ) {

		int32_t x = i >> 2;
		int32_t y = i & 3;
		int32_t half = ( flip ? y : x ) >> 1;
		const int32_t* pair = moves [ half ? ( block [ 3 ] >> 2 ) & 7 : block [ 3 ] >> 5 ];
		uint32_t pick = ( ( picks >> ( 15 + i ) ) & 2 ) | ( ( picks >> i ) & 1 );
		int32_t move = pick & 1 ? pair [ 1 ] : solid ? pair [ 0 ] : 0;
		uint16_t* out = rgba + ( y * 4 + x ) * 4;
		bool hole = !solid && pick == 2;

		for ( int32_t c = 0; c < 3; c++ )
			out [ c ] = hole ? 0 : etc_limit ( bases [ half ] [ c ] + ( pick & 2 ? -move : move ) );

		out [ 3 ] = hole ? 0 : 255;

	}

}

int32_t image::etc_ramp ( uint32_t table, uint32_t pick ) {

	constexpr int8_t steps [ 16 ] [ 4 ] = {

		{ 2, 5, 8, 14 }, { 2, 6, 9, 12 }, { 1, 4, 7, 12 }, { 1, 3, 5, 12 },
		{ 2, 5, 7, 11 }, { 2, 6, 8, 10 }, { 3, 6, 7, 10 }, { 2, 4, 7, 10 },
		{ 1, 5, 7, 9 }, { 1, 4, 7, 9 }, { 1, 3, 7, 9 }, { 1, 4, 6, 9 },
		{ 2, 3, 6, 9 }, { 0, 1, 2, 9 }, { 3, 5, 7, 8 }, { 2, 4, 6, 8 }

	};

	int32_t step = steps [ table ] [ pick & 3 ];

	return pick & 4 ? step : -step - 1;

}

void image::etc_alphas ( const uint8_t* block, uint16_t* rgba ) {

	uint64_t picks = stock::read_be64 ( block );
	int32_t scale = block [ 1 ] >> 4;

	for ( int32_t i = 0; i < 16; i++ )
		rgba [ ( ( i & 3 ) * 4 + ( i >> 2 ) ) * 4 + 3 ] = etc_limit ( block [ 0 ] + scale * etc_ramp ( block [ 1 ] & 15, static_cast < uint32_t > ( picks >> ( 45 - i * 3 ) ) & 7 ) );

}

void image::etc_eleven_bits ( const uint8_t* block, int32_t channel, bool negatives, uint16_t* rgba ) {

	uint64_t picks = stock::read_be64 ( block );
	int32_t scale = ( block [ 1 ] >> 4 ) ? ( block [ 1 ] >> 4 ) * 8 : 1;
	int32_t base = negatives ? stock::max ( static_cast < int32_t > ( static_cast < int8_t > ( block [ 0 ] ) ), -127 ) * 8 : block [ 0 ] * 8 + 4;

	for ( int32_t i = 0; i < 16; i++ ) {

		int32_t value = base + scale * etc_ramp ( block [ 1 ] & 15, static_cast < uint32_t > ( picks >> ( 45 - i * 3 ) ) & 7 );

		if ( negatives )
			value = ( ( stock::clamp ( value, -1023, 1023 ) + 1023 ) * 65535 + 1023 ) / 2046;
		else
			value = ( stock::clamp ( value, 0, 2047 ) * 65535 + 1023 ) / 2047;

		rgba [ ( ( i & 3 ) * 4 + ( i >> 2 ) ) * 4 + channel ] = static_cast < uint16_t > ( value );

	}

}