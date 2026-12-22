#include "image/blocks/colors/colors.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"

void image::bc1_colors ( const uint8_t* block, bool clear, uint16_t* rgba ) {

	uint32_t ends [ 2 ] = { stock::read_le16 ( block ), stock::read_le16 ( block + 2 ) };
	uint32_t picks = stock::read_le32 ( block + 4 );
	uint32_t colors [ 4 ] [ 4 ] = { };

	for ( int32_t i = 0; i < 2; i++ ) {

		uint32_t red = ends [ i ] >> 11;
		uint32_t green = ( ends [ i ] >> 5 ) & 63;
		uint32_t blue = ends [ i ] & 31;

		colors [ i ] [ 0 ] = ( red << 3 ) | ( red >> 2 );
		colors [ i ] [ 1 ] = ( green << 2 ) | ( green >> 4 );
		colors [ i ] [ 2 ] = ( blue << 3 ) | ( blue >> 2 );

	}

	bool four = !clear || ends [ 0 ] > ends [ 1 ];

	for ( int32_t c = 0; c < 3; c++ ) {

		uint32_t a = colors [ 0 ] [ c ];
		uint32_t b = colors [ 1 ] [ c ];

		colors [ 2 ] [ c ] = four ? ( a * 2 + b + 1 ) / 3 : ( a + b + 1 ) / 2;
		colors [ 3 ] [ c ] = four ? ( a + b * 2 + 1 ) / 3 : 0;

	}

	for ( int32_t i = 0; i < 16; i++ ) {

		uint32_t pick = ( picks >> ( i * 2 ) ) & 3;

		for ( int32_t c = 0; c < 3; c++ )
			rgba [ i * 4 + c ] = static_cast < uint16_t > ( colors [ pick ] [ c ] );

		rgba [ i * 4 + 3 ] = four || pick < 3 ? 255 : 0;

	}

}

void image::bc3_ramp ( const uint8_t* block, int32_t channel, uint16_t* rgba ) {

	uint32_t a = block [ 0 ];
	uint32_t b = block [ 1 ];
	uint32_t steps = a > b ? 7 : 5;
	uint64_t picks = stock::read_le64 ( block ) >> 16;
	uint32_t ramp [ 8 ] = { a, b, 0, 0, 0, 0, 0, 255 };

	for ( uint32_t i = 1; i < steps; i++ )
		ramp [ i + 1 ] = ( a * ( steps - i ) + b * i + steps / 2 ) / steps;

	for ( int32_t i = 0; i < 16; i++ )
		rgba [ i * 4 + channel ] = static_cast < uint16_t > ( ramp [ ( picks >> ( i * 3 ) ) & 7 ] );

}

void image::bc4_signed_ramp ( const uint8_t* block, int32_t channel, uint16_t* rgba ) {

	int32_t a = stock::max ( static_cast < int32_t > ( static_cast < int8_t > ( block [ 0 ] ) ), -127 );
	int32_t b = stock::max ( static_cast < int32_t > ( static_cast < int8_t > ( block [ 1 ] ) ), -127 );
	int32_t steps = a > b ? 7 : 5;
	uint64_t picks = stock::read_le64 ( block ) >> 16;
	int32_t ramp [ 8 ] = { a * steps, b * steps, 0, 0, 0, 0, -127 * steps, 127 * steps };

	for ( int32_t i = 1; i < steps; i++ )
		ramp [ i + 1 ] = a * ( steps - i ) + b * i;

	for ( int32_t i = 0; i < 16; i++ )
		rgba [ i * 4 + channel ] = static_cast < uint16_t > ( ( ( ramp [ ( picks >> ( i * 3 ) ) & 7 ] + 127 * steps ) * 255 + 127 * steps ) / ( 254 * steps ) );

}

void image::bc2_alphas ( const uint8_t* block, uint16_t* rgba ) {

	uint64_t alphas = stock::read_le64 ( block );

	for ( int32_t i = 0; i < 16; i++ )
		rgba [ i * 4 + 3 ] = static_cast < uint16_t > ( ( ( alphas >> ( i * 4 ) ) & 15 ) * 17 );

}