#include "image/jpeg_writing/jpeg_writing.h"
#include "image/jpeg/jpeg.h"
#include "image/picture/picture.h"
#include "jobs/loops/loops.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

constinit const uint8_t image::jpeg_steps [ 2 ] [ 64 ] = {

	{
		16, 11, 10, 16, 24, 40, 51, 61,
		12, 12, 14, 19, 26, 58, 60, 55,
		14, 13, 16, 24, 40, 57, 69, 56,
		14, 17, 22, 29, 51, 87, 80, 62,
		18, 22, 37, 56, 68, 109, 103, 77,
		24, 35, 55, 64, 81, 104, 113, 92,
		49, 64, 78, 87, 103, 121, 120, 101,
		72, 92, 95, 98, 112, 100, 103, 99
	},

	{
		17, 18, 24, 47, 99, 99, 99, 99,
		18, 21, 26, 66, 99, 99, 99, 99,
		24, 26, 56, 99, 99, 99, 99, 99,
		47, 66, 99, 99, 99, 99, 99, 99,
		99, 99, 99, 99, 99, 99, 99, 99,
		99, 99, 99, 99, 99, 99, 99, 99,
		99, 99, 99, 99, 99, 99, 99, 99,
		99, 99, 99, 99, 99, 99, 99, 99
	}

};

constinit const image::jpeg_code_kind image::jpeg_even_codes [ 2 ] = {

	{ { 0, 1, 5, 1, 1, 1, 1, 1, 1 }, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }, 12 },
	{ { 0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }, 12 }

};

constinit const image::jpeg_code_kind image::jpeg_wave_codes [ 2 ] = {

	{
		{ 0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 125 },
		{
			0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07, 0x22, 0x71,
			0x14, 0x32, 0x81, 0x91, 0xA1, 0x08, 0x23, 0x42, 0xB1, 0xC1, 0x15, 0x52, 0xD1, 0xF0, 0x24, 0x33, 0x62, 0x72,
			0x82, 0x09, 0x0A, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x34, 0x35, 0x36, 0x37,
			0x38, 0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59,
			0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x83,
			0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3,
			0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3,
			0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xE1, 0xE2,
			0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA
		},
		162
	},

	{
		{ 0, 2, 1, 2, 4, 4, 3, 4, 7, 5, 4, 4, 0, 1, 2, 119 },
		{
			0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71, 0x13, 0x22,
			0x32, 0x81, 0x08, 0x14, 0x42, 0x91, 0xA1, 0xB1, 0xC1, 0x09, 0x23, 0x33, 0x52, 0xF0, 0x15, 0x62, 0x72, 0xD1,
			0x0A, 0x16, 0x24, 0x34, 0xE1, 0x25, 0xF1, 0x17, 0x18, 0x19, 0x1A, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x35, 0x36,
			0x37, 0x38, 0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58,
			0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A,
			0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A,
			0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA,
			0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA,
			0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA
		},
		162
	}

};

bool image::jpeg_write ( const uint8_t* rgba, int32_t width, int32_t height, int32_t quality, jobs::pool& on, stock::list < uint8_t >& out ) {

	jpeg_writer made;

	out.clear ( );

	if ( !rgba || !size_allowed ( width, height ) )
		return false;

	float coarse = quality < 50 ? 50.0f / static_cast < float > ( stock::max ( quality, 1 ) ) : 2.0f - static_cast < float > ( stock::min ( quality, 100 ) ) / 50.0f;

	made.pixels = rgba;
	made.width = width;
	made.height = height;

	for ( int32_t x = 0; x < 8; x++ )
		for ( int32_t u = 0; u < 8; u++ )
			made.basis [ u * 8 + x ] = ( u == 0 ? 0.35355339f : 0.5f ) * stock::cos ( static_cast < float > ( ( 2 * x + 1 ) * u ) * stock::pi_float / 16.0f );

	for ( int32_t kind = 0; kind < 2; kind++ ) {

		for ( int32_t i = 0; i < 64; i++ ) {

			made.steps [ kind ] [ i ] = static_cast < uint8_t > ( stock::clamp ( static_cast < float > ( jpeg_steps [ kind ] [ i ] ) * coarse + 0.5f, 1.0f, 255.0f ) );
			made.shares [ kind ] [ i ] = 1.0f / static_cast < float > ( made.steps [ kind ] [ i ] );

		}

		jpeg_code_build ( jpeg_even_codes [ kind ], made.even [ kind ] );
		jpeg_code_build ( jpeg_wave_codes [ kind ], made.wave [ kind ] );

	}

	int32_t rows = ( height + 15 ) / 16;
	stock::list < jpeg_bits_out > pieces;

	pieces.resize ( rows );
	jobs::parallel_for ( on, rows, 1, [ & ] ( const jobs::piece& part ) {

		for ( int64_t row = part.begin; row < part.end; row++ )
			jpeg_write_row ( made, static_cast < int32_t > ( row ), pieces [ static_cast < int32_t > ( row ) ] );

	} );

	jpeg_write_head ( made, out );

	for ( int32_t row = 0; row < rows; row++ ) {

		out.add ( pieces [ row ].bytes.data ( ), pieces [ row ].bytes.count ( ) );
		out.push ( 0xFF );
		out.push ( row + 1 < rows ? static_cast < uint8_t > ( 0xD0 | ( row & 7 ) ) : 0xD9 );

	}

	return true;

}

void image::jpeg_code_build ( const jpeg_code_kind& from, jpeg_codes& out ) {

	uint32_t code = 0;
	int32_t at = 0;

	for ( int32_t size = 1; size <= 16; size++ ) {

		for ( int32_t i = 0; i < from.counts [ size - 1 ]; i++, at++, code++ ) {

			out.bits [ from.values [ at ] ] = static_cast < uint16_t > ( code );
			out.sizes [ from.values [ at ] ] = static_cast < uint8_t > ( size );

		}

		code <<= 1;

	}

}

void image::jpeg_write_head ( const jpeg_writer& of, stock::list < uint8_t >& out ) {

	const uint8_t opening [ ] = { 0xFF, 0xD8, 0xFF, 0xE0, 0, 16, 'J', 'F', 'I', 'F', 0, 1, 1, 0, 0, 1, 0, 1, 0, 0 };
	const uint8_t frame [ ] = { 0xFF, 0xC0, 0, 17, 8, static_cast < uint8_t > ( of.height >> 8 ), static_cast < uint8_t > ( of.height ), static_cast < uint8_t > ( of.width >> 8 ), static_cast < uint8_t > ( of.width ), 3, 1, 0x22, 0, 2, 0x11, 1, 3, 0x11, 1 };
	int32_t across = ( of.width + 15 ) / 16;
	const uint8_t interval [ ] = { 0xFF, 0xDD, 0, 4, static_cast < uint8_t > ( across >> 8 ), static_cast < uint8_t > ( across ) };
	const uint8_t scan [ ] = { 0xFF, 0xDA, 0, 12, 3, 1, 0x00, 2, 0x11, 3, 0x11, 0, 63, 0 };

	out.add ( opening, sizeof ( opening ) );

	for ( uint8_t kind = 0; kind < 2; kind++ ) {

		const uint8_t table [ ] = { 0xFF, 0xDB, 0, 67, kind };

		out.add ( table, sizeof ( table ) );

		for ( int32_t i = 0; i < 64; i++ )
			out.push ( of.steps [ kind ] [ jpeg_order [ i ] ] );

	}

	out.add ( frame, sizeof ( frame ) );

	for ( uint8_t kind = 0; kind < 2; kind++ ) {

		jpeg_write_codes ( jpeg_even_codes [ kind ], kind, out );
		jpeg_write_codes ( jpeg_wave_codes [ kind ], static_cast < uint8_t > ( 0x10 | kind ), out );

	}

	out.add ( interval, sizeof ( interval ) );
	out.add ( scan, sizeof ( scan ) );

}

void image::jpeg_write_codes ( const jpeg_code_kind& from, uint8_t name, stock::list < uint8_t >& out ) {

	const uint8_t head [ ] = { 0xFF, 0xC4, 0, static_cast < uint8_t > ( 19 + from.used ), name };

	out.add ( head, sizeof ( head ) );
	out.add ( from.counts, 16 );
	out.add ( from.values, from.used );

}

void image::jpeg_write_row ( const jpeg_writer& of, int32_t row, jpeg_bits_out& out ) {

	int32_t previous [ 3 ] = { };
	float blocks [ JPEG_WRITING_BLOCKS ] [ 64 ];

	for ( int32_t left = 0; left < of.width; left += 16 ) {

		jpeg_colors ( of, left, row * 16, blocks );

		for ( int32_t i = 0; i < JPEG_WRITING_BLOCKS; i++ )
			jpeg_write_block ( of, i < 4 ? 0 : 1, blocks [ i ], previous [ i < 4 ? 0 : i - 3 ], out );

	}

	if ( out.count > 0 )
		jpeg_put ( out, ( 1u << ( 8 - out.count ) ) - 1, 8 - out.count );

}

void image::jpeg_colors ( const jpeg_writer& of, int32_t left, int32_t top, float blocks [ JPEG_WRITING_BLOCKS ] [ 64 ] ) {

	for ( int32_t i = 0; i < 64; i++ )
		blocks [ 4 ] [ i ] = blocks [ 5 ] [ i ] = 0.0f;

	for ( int32_t y = 0; y < 16; y++ ) {

		const uint8_t* line = of.pixels + static_cast < int64_t > ( stock::min ( top + y, of.height - 1 ) ) * of.width * 4;

		for ( int32_t x = 0; x < 16; x++ ) {

			const uint8_t* at = line + stock::min ( left + x, of.width - 1 ) * 4;
			float red = static_cast < float > ( at [ 0 ] );
			float green = static_cast < float > ( at [ 1 ] );
			float blue = static_cast < float > ( at [ 2 ] );
			int32_t small = ( y >> 1 ) * 8 + ( x >> 1 );

			blocks [ ( y >> 3 ) * 2 + ( x >> 3 ) ] [ ( y & 7 ) * 8 + ( x & 7 ) ] = 0.299f * red + 0.587f * green + 0.114f * blue - 128.0f;
			blocks [ 4 ] [ small ] += ( -0.168736f * red - 0.331264f * green + 0.5f * blue ) * 0.25f;
			blocks [ 5 ] [ small ] += ( 0.5f * red - 0.418688f * green - 0.081312f * blue ) * 0.25f;

		}

	}

}

void image::jpeg_forward ( const float* basis, const float* samples, float* out ) {

	float rows [ 64 ];

	for ( int32_t y = 0; y < 8; y++ ) {

		for ( int32_t u = 0; u < 8; u++ ) {

			float total = 0.0f;

			for ( int32_t x = 0; x < 8; x++ )
				total += basis [ u * 8 + x ] * samples [ y * 8 + x ];

			rows [ y * 8 + u ] = total;

		}

	}

	for ( int32_t v = 0; v < 8; v++ ) {

		for ( int32_t u = 0; u < 8; u++ ) {

			float total = 0.0f;

			for ( int32_t y = 0; y < 8; y++ )
				total += basis [ v * 8 + y ] * rows [ y * 8 + u ];

			out [ v * 8 + u ] = total;

		}

	}

}

void image::jpeg_write_block ( const jpeg_writer& of, int32_t kind, const float* samples, int32_t& previous, jpeg_bits_out& out ) {

	float waves [ 64 ];
	int32_t zeros = 0;

	jpeg_forward ( of.basis, samples, waves );

	int32_t even = static_cast < int32_t > ( stock::floor ( waves [ 0 ] * of.shares [ kind ] [ 0 ] + 0.5f ) );

	jpeg_put_value ( out, of.even [ kind ], 0, even - previous );
	previous = even;

	for ( int32_t i = 1; i < 64; i++ ) {

		int32_t at = jpeg_order [ i ];
		int32_t value = static_cast < int32_t > ( stock::floor ( waves [ at ] * of.shares [ kind ] [ at ] + 0.5f ) );

		if ( value == 0 ) {

			zeros++;

			continue;

		}

		for ( ; zeros > 15; zeros -= 16 )
			jpeg_put ( out, of.wave [ kind ].bits [ 0xF0 ], of.wave [ kind ].sizes [ 0xF0 ] );

		jpeg_put_value ( out, of.wave [ kind ], zeros, stock::clamp ( value, -1023, 1023 ) );
		zeros = 0;

	}

	if ( zeros > 0 )
		jpeg_put ( out, of.wave [ kind ].bits [ 0 ], of.wave [ kind ].sizes [ 0 ] );

}

void image::jpeg_put ( jpeg_bits_out& out, uint32_t bits, int32_t count ) {

	out.held = ( out.held << count ) | bits;
	out.count += count;

	while ( out.count >= 8 ) {

		uint8_t made = static_cast < uint8_t > ( out.held >> ( out.count - 8 ) );

		out.bytes.push ( made );
		out.count -= 8;

		if ( made == 0xFF )
			out.bytes.push ( 0 );

	}

}

void image::jpeg_put_value ( jpeg_bits_out& out, const jpeg_codes& codes, int32_t zeros, int32_t value ) {

	uint32_t size = 0;

	for ( uint32_t left = static_cast < uint32_t > ( value < 0 ? -value : value ); left != 0; left >>= 1 )
		size++;

	uint32_t name = static_cast < uint32_t > ( zeros ) << 4 | size;

	jpeg_put ( out, codes.bits [ name ], codes.sizes [ name ] );

	if ( size > 0 )
		jpeg_put ( out, static_cast < uint32_t > ( value < 0 ? value - 1 : value ) & ( ( 1u << size ) - 1 ), static_cast < int32_t > ( size ) );

}