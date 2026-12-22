#include "tests/jpeg_tools/jpeg_tools.h"
#include "image/output/output.h"
#include "stock/codecs/huffman/huffman.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void tests::jpeg_write ( const image::picture& from, const jpeg_options& options, stock::list < uint8_t >& into ) {

	jpeg_writer writer;
	const uint8_t adobe [ 16 ] = { 0xFF, 0xEE, 0, 14, 'A', 'd', 'o', 'b', 'e', 0, 100, 0, 0, 0, 0, 0 };

	writer.options = options;
	writer.plane_count = from.channels ( );
	jpeg_write_steps ( writer );
	jpeg_write_planes ( writer, from );
	into.clear ( );
	image::put_be16 ( into, 0xFFD8 );

	if ( options.adobe )
		image::put_bytes ( into, adobe, 16 );

	for ( int32_t i = 0; i < 2; i++ ) {

		image::put_be16 ( into, 0xFFDB );
		image::put_be16 ( into, 67 );
		image::put8 ( into, static_cast < uint32_t > ( i ) );

		for ( int32_t k = 0; k < 64; k++ )
			image::put8 ( into, writer.steps [ i ] [ image::jpeg_order [ k ] ] );

	}

	image::put_be16 ( into, options.progressive ? 0xFFC2 : 0xFFC0 );
	image::put_be16 ( into, static_cast < uint32_t > ( 8 + writer.plane_count * 3 ) );
	image::put8 ( into, 8 );
	image::put_be16 ( into, static_cast < uint32_t > ( from.height ) );
	image::put_be16 ( into, static_cast < uint32_t > ( from.width ) );
	image::put8 ( into, static_cast < uint32_t > ( writer.plane_count ) );

	for ( int32_t i = 0; i < writer.plane_count; i++ ) {

		image::put8 ( into, static_cast < uint32_t > ( i + 1 ) );
		image::put8 ( into, static_cast < uint32_t > ( writer.planes [ i ].wide * 16 + writer.planes [ i ].high ) );
		image::put8 ( into, static_cast < uint32_t > ( writer.planes [ i ].table ) );

	}

	if ( writer.options.restart > 0 ) {

		image::put_be16 ( into, 0xFFDD );
		image::put_be16 ( into, 4 );
		image::put_be16 ( into, static_cast < uint32_t > ( writer.options.restart ) );

	}

	if ( !options.progressive ) {

		jpeg_write_scan ( writer, -1, image::jpeg_pass ( ), into );

	} else {

		const int32_t planes [ JPEG_TOOLS_PASSES ] = { -1, 0, 2, 1, 0, 0, -1, 2, 1, 0 };
		const image::jpeg_pass passes [ JPEG_TOOLS_PASSES ] = { { 0, 0, 0, 1 }, { 1, 5, 0, 2 }, { 1, 63, 0, 1 }, { 1, 63, 0, 1 }, { 6, 63, 0, 2 }, { 1, 63, 2, 1 }, { 0, 0, 1, 0 }, { 1, 63, 1, 0 }, { 1, 63, 1, 0 }, { 1, 63, 1, 0 } };

		for ( int32_t i = 0; i < JPEG_TOOLS_PASSES; i++ )
			if ( planes [ i ] < writer.plane_count )
				jpeg_write_scan ( writer, planes [ i ], passes [ i ], into );

	}

	image::put_be16 ( into, 0xFFD9 );

}

void tests::jpeg_write_steps ( jpeg_writer& writer ) {

	const uint8_t bright [ 64 ] = { 16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55, 14, 13, 16, 24, 40, 57, 69, 56, 14, 17, 22, 29, 51, 87, 80, 62, 18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113, 92, 49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99 };
	const uint8_t color [ 64 ] = { 17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99, 24, 26, 56, 99, 99, 99, 99, 99, 47, 66, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99 };
	int32_t quality = writer.options.quality;
	int32_t scale = quality < 50 ? 5000 / quality : 200 - quality * 2;

	for ( int32_t i = 0; i < 64; i++ ) {

		writer.steps [ 0 ] [ i ] = static_cast < uint16_t > ( stock::clamp ( ( bright [ i ] * scale + 50 ) / 100, 1, 255 ) );
		writer.steps [ 1 ] [ i ] = static_cast < uint16_t > ( stock::clamp ( ( color [ i ] * scale + 50 ) / 100, 1, 255 ) );

	}

	for ( int32_t x = 0; x < 8; x++ )
		for ( int32_t u = 0; u < 8; u++ )
			writer.basis [ x * 8 + u ] = ( u == 0 ? 0.70710678f : 1.0f ) * stock::cos ( static_cast < float > ( ( 2 * x + 1 ) * u ) * stock::pi_float / 16.0f );

}

float tests::jpeg_write_sample ( const image::picture& from, int32_t x, int32_t y, int32_t which ) {

	const uint8_t* at = from.row ( stock::min ( y, from.height - 1 ) ) + static_cast < int64_t > ( stock::min ( x, from.width - 1 ) ) * from.channels ( );

	if ( from.channels ( ) != 3 )
		return at [ which ];

	float red = at [ 0 ];
	float green = at [ 1 ];
	float blue = at [ 2 ];

	if ( which == 0 )
		return 0.299f * red + 0.587f * green + 0.114f * blue;

	if ( which == 1 )
		return 128.0f - 0.168735892f * red - 0.331264108f * green + 0.5f * blue;

	return 128.0f + 0.5f * red - 0.418687589f * green - 0.081312411f * blue;

}

void tests::jpeg_write_planes ( jpeg_writer& writer, const image::picture& from ) {

	int32_t most = writer.plane_count != 3 || writer.options.full_color ? 1 : 2;

	writer.mcus_wide = ( from.width + most * 8 - 1 ) / ( most * 8 );
	writer.mcus_high = ( from.height + most * 8 - 1 ) / ( most * 8 );

	for ( int32_t i = 0; i < writer.plane_count; i++ ) {

		jpeg_plane& plane = writer.planes [ i ];

		plane.wide = i == 0 ? most : 1;
		plane.high = plane.wide;
		plane.table = i == 0 ? 0 : 1;
		plane.blocks_wide = writer.mcus_wide * plane.wide;
		plane.blocks_high = writer.mcus_high * plane.high;
		plane.inside_wide = ( ( from.width * plane.wide + most - 1 ) / most + 7 ) / 8;
		plane.inside_high = ( ( from.height * plane.high + most - 1 ) / most + 7 ) / 8;
		plane.coefficients.resize ( plane.blocks_wide * plane.blocks_high * 64 );

		int32_t step = most / plane.wide;

		for ( int32_t block = 0; block < plane.blocks_wide * plane.blocks_high; block++ ) {

			float samples [ 64 ];
			int32_t left = block % plane.blocks_wide * 8;
			int32_t top = block / plane.blocks_wide * 8;

			for ( int32_t k = 0; k < 64; k++ ) {

				float total = 0.0f;

				for ( int32_t part = 0; part < step * step; part++ )
					total += jpeg_write_sample ( from, ( left + k % 8 ) * step + part % step, ( top + k / 8 ) * step + part / step, i );

				samples [ k ] = total / static_cast < float > ( step * step ) - 128.0f;

			}

			jpeg_write_forward ( writer, samples, writer.steps [ plane.table ], plane.coefficients.data ( ) + static_cast < int64_t > ( block ) * 64 );

		}

	}

}

void tests::jpeg_write_forward ( const jpeg_writer& writer, const float* samples, const uint16_t* steps, int16_t* out ) {

	float half [ 64 ];

	for ( int32_t y = 0; y < 8; y++ ) {

		for ( int32_t u = 0; u < 8; u++ ) {

			float total = 0.0f;

			for ( int32_t x = 0; x < 8; x++ )
				total += samples [ y * 8 + x ] * writer.basis [ x * 8 + u ];

			half [ y * 8 + u ] = total;

		}

	}

	for ( int32_t v = 0; v < 8; v++ ) {

		for ( int32_t u = 0; u < 8; u++ ) {

			float total = 0.0f;

			for ( int32_t y = 0; y < 8; y++ )
				total += half [ y * 8 + u ] * writer.basis [ y * 8 + v ];

			total = total * 0.25f / static_cast < float > ( steps [ v * 8 + u ] );
			out [ v * 8 + u ] = static_cast < int16_t > ( total < 0.0f ? total - 0.5f : total + 0.5f );

		}

	}

}

int32_t tests::jpeg_write_size ( int32_t value ) {

	int32_t left = value < 0 ? -value : value;
	int32_t size = 0;

	for ( ; left > 0; left >>= 1 )
		size++;

	return size;

}

void tests::jpeg_write_token ( jpeg_writer& writer, int32_t table, int32_t symbol, int32_t bits, int32_t count ) {

	jpeg_token made;

	made.table = static_cast < uint8_t > ( table );
	made.symbol = static_cast < uint8_t > ( symbol );
	made.count = static_cast < uint8_t > ( count );
	made.bits = static_cast < uint32_t > ( bits ) & ( ( 1u << count ) - 1u );
	writer.tokens.push ( made );

}

void tests::jpeg_write_kept ( jpeg_writer& writer, stock::list < uint8_t >& kept ) {

	for ( uint8_t one : kept )
		jpeg_write_token ( writer, JPEG_TOOLS_RAW, 0, one, 1 );

	kept.clear ( );

}

void tests::jpeg_write_end_run ( jpeg_writer& writer, int32_t table ) {

	if ( writer.end_run == 0 )
		return;

	int32_t size = jpeg_write_size ( writer.end_run ) - 1;

	jpeg_write_token ( writer, table, size << 4, writer.end_run, size );
	jpeg_write_kept ( writer, writer.kept );
	writer.end_run = 0;

}

void tests::jpeg_write_block ( jpeg_writer& writer, jpeg_plane& plane, const int16_t* block, const image::jpeg_pass& pass ) {

	int32_t table = plane.table + 2;
	int32_t run = 0;

	if ( pass.first == 0 ) {

		if ( pass.high != 0 ) {

			jpeg_write_token ( writer, JPEG_TOOLS_RAW, 0, block [ 0 ] >> pass.low, 1 );

			return;

		}

		int32_t value = block [ 0 ] >> pass.low;
		int32_t change = value - plane.previous;
		int32_t size = jpeg_write_size ( change );

		plane.previous = value;
		jpeg_write_token ( writer, plane.table, size, change < 0 ? change - 1 : change, size );

	}

	if ( pass.high != 0 ) {

		jpeg_write_refine ( writer, plane, block, pass );

		return;

	}

	for ( int32_t k = stock::max ( pass.first, 1 ); k <= pass.last; k++ ) {

		int32_t value = block [ image::jpeg_order [ k ] ];

		value = value < 0 ? -( -value >> pass.low ) : value >> pass.low;

		if ( value == 0 ) {

			run++;

			continue;

		}

		jpeg_write_end_run ( writer, table );

		for ( ; run > 15; run -= 16 )
			jpeg_write_token ( writer, table, 0xF0, 0, 0 );

		int32_t size = jpeg_write_size ( value );

		jpeg_write_token ( writer, table, run * 16 + size, value < 0 ? value - 1 : value, size );
		run = 0;

	}

	if ( run == 0 )
		return;

	writer.end_run++;

	if ( !writer.options.progressive || writer.end_run == JPEG_TOOLS_RUN_MOST )
		jpeg_write_end_run ( writer, table );

}

void tests::jpeg_write_refine ( jpeg_writer& writer, const jpeg_plane& plane, const int16_t* block, const image::jpeg_pass& pass ) {

	stock::list < uint8_t > waiting;
	int32_t table = plane.table + 2;
	int32_t last_new = 0;
	int32_t run = 0;

	for ( int32_t k = pass.first; k <= pass.last; k++ ) {

		int32_t value = block [ image::jpeg_order [ k ] ];

		if ( ( ( value < 0 ? -value : value ) >> pass.low ) == 1 )
			last_new = k;

	}

	for ( int32_t k = pass.first; k <= pass.last; k++ ) {

		int32_t value = block [ image::jpeg_order [ k ] ];
		int32_t size = ( value < 0 ? -value : value ) >> pass.low;

		if ( size == 0 ) {

			run++;

			continue;

		}

		for ( ; run > 15 && k <= last_new; run -= 16 ) {

			jpeg_write_end_run ( writer, table );
			jpeg_write_token ( writer, table, 0xF0, 0, 0 );
			jpeg_write_kept ( writer, waiting );

		}

		if ( size > 1 ) {

			waiting.push ( static_cast < uint8_t > ( size & 1 ) );

			continue;

		}

		jpeg_write_end_run ( writer, table );
		jpeg_write_token ( writer, table, run * 16 + 1, value < 0 ? 0 : 1, 1 );
		jpeg_write_kept ( writer, waiting );
		run = 0;

	}

	if ( run == 0 && waiting.empty ( ) )
		return;

	writer.end_run++;
	writer.kept.add ( waiting.data ( ), waiting.count ( ) );

	if ( writer.end_run == JPEG_TOOLS_RUN_MOST )
		jpeg_write_end_run ( writer, table );

}

void tests::jpeg_write_scan ( jpeg_writer& writer, int32_t which, const image::jpeg_pass& pass, stock::list < uint8_t >& into ) {

	int32_t first = which < 0 ? 0 : which;
	int32_t count = which < 0 ? writer.plane_count : 1;
	jpeg_plane& only = writer.planes [ first ];
	int32_t units = count == 1 ? only.inside_wide * only.inside_high : writer.mcus_wide * writer.mcus_high;

	writer.tokens.clear ( );

	for ( int32_t i = 0; i < writer.plane_count; i++ )
		writer.planes [ i ].previous = 0;

	for ( int32_t unit = 0; unit < units; unit++ ) {

		if ( writer.options.restart > 0 && unit > 0 && unit % writer.options.restart == 0 ) {

			jpeg_write_end_run ( writer, only.table + 2 );
			jpeg_write_token ( writer, JPEG_TOOLS_RESTART, 0, 0, 0 );

			for ( int32_t i = 0; i < writer.plane_count; i++ )
				writer.planes [ i ].previous = 0;

		}

		if ( count == 1 ) {

			int32_t block = unit / only.inside_wide * only.blocks_wide + unit % only.inside_wide;

			jpeg_write_block ( writer, only, only.coefficients.data ( ) + static_cast < int64_t > ( block ) * 64, pass );

			continue;

		}

		for ( int32_t i = 0; i < count; i++ ) {

			jpeg_plane& plane = writer.planes [ i ];

			for ( int32_t k = 0; k < plane.wide * plane.high; k++ ) {

				int32_t column = unit % writer.mcus_wide * plane.wide + k % plane.wide;
				int32_t row = unit / writer.mcus_wide * plane.high + k / plane.wide;

				jpeg_write_block ( writer, plane, plane.coefficients.data ( ) + ( static_cast < int64_t > ( row ) * plane.blocks_wide + column ) * 64, pass );

			}

		}

	}

	jpeg_write_end_run ( writer, only.table + 2 );

	int32_t counts [ JPEG_TOOLS_TABLES * JPEG_TOOLS_SYMBOLS ] = { };
	uint8_t lengths [ JPEG_TOOLS_TABLES * JPEG_TOOLS_SYMBOLS ] = { };
	uint16_t codes [ JPEG_TOOLS_TABLES * JPEG_TOOLS_SYMBOLS ] = { };

	for ( const jpeg_token& one : writer.tokens )
		if ( one.table < JPEG_TOOLS_TABLES )
			counts [ one.table * JPEG_TOOLS_SYMBOLS + one.symbol ]++;

	for ( int32_t table = 0; table < JPEG_TOOLS_TABLES; table++ ) {

		int32_t at = table * JPEG_TOOLS_SYMBOLS;
		bool used = false;

		for ( int32_t i = 0; i < 256; i++ )
			used = used || counts [ at + i ] > 0;

		if ( !used )
			continue;

		jpeg_write_lengths ( counts + at, lengths + at );
		stock::huffman_codes ( lengths + at, JPEG_TOOLS_SYMBOLS, codes + at );
		jpeg_write_table ( lengths + at, table, into );

	}

	image::put_be16 ( into, 0xFFDA );
	image::put_be16 ( into, static_cast < uint32_t > ( 6 + count * 2 ) );
	image::put8 ( into, static_cast < uint32_t > ( count ) );

	for ( int32_t i = first; i < first + count; i++ ) {

		image::put8 ( into, static_cast < uint32_t > ( i + 1 ) );
		image::put8 ( into, static_cast < uint32_t > ( writer.planes [ i ].table * 17 ) );

	}

	image::put8 ( into, static_cast < uint32_t > ( pass.first ) );
	image::put8 ( into, static_cast < uint32_t > ( pass.last ) );
	image::put8 ( into, static_cast < uint32_t > ( pass.high * 16 + pass.low ) );
	jpeg_write_tokens ( writer, lengths, codes, into );

}

void tests::jpeg_write_lengths ( const int32_t* counts, uint8_t* lengths ) {

	int32_t weights [ JPEG_TOOLS_SYMBOLS ];
	int32_t longest = 0;

	for ( int32_t i = 0; i < 256; i++ )
		weights [ i ] = counts [ i ] * 2;

	weights [ 256 ] = 1;
	stock::huffman_lengths ( weights, JPEG_TOOLS_SYMBOLS, HUFFMAN_LENGTH_MOST, lengths );

	for ( int32_t i = 1; i < JPEG_TOOLS_SYMBOLS; i++ )
		if ( lengths [ i ] > lengths [ longest ] )
			longest = i;

	stock::swap ( lengths [ longest ], lengths [ 256 ] );

}

void tests::jpeg_write_table ( const uint8_t* lengths, int32_t table, stock::list < uint8_t >& into ) {

	int32_t amounts [ 17 ] = { };
	int32_t total = 0;

	for ( int32_t i = 0; i < 256; i++ ) {

		if ( lengths [ i ] == 0 )
			continue;

		amounts [ lengths [ i ] ]++;
		total++;

	}

	image::put_be16 ( into, 0xFFC4 );
	image::put_be16 ( into, static_cast < uint32_t > ( 19 + total ) );
	image::put8 ( into, static_cast < uint32_t > ( table / 2 * 16 + table % 2 ) );

	for ( int32_t length = 1; length <= 16; length++ )
		image::put8 ( into, static_cast < uint32_t > ( amounts [ length ] ) );

	for ( int32_t length = 1; length <= 16; length++ )
		for ( int32_t i = 0; i < 256; i++ )
			if ( lengths [ i ] == length )
				image::put8 ( into, static_cast < uint32_t > ( i ) );

}

void tests::jpeg_write_tokens ( const jpeg_writer& writer, const uint8_t* lengths, const uint16_t* codes, stock::list < uint8_t >& into ) {

	uint64_t held = 0;
	int32_t pending = 0;
	int32_t restarts = 0;

	for ( int32_t i = 0; i <= writer.tokens.count ( ); i++ ) {

		bool last = i == writer.tokens.count ( );
		const jpeg_token one = last ? jpeg_token ( ) : writer.tokens [ i ];
		bool closes = last || one.table == JPEG_TOOLS_RESTART;

		if ( closes && pending > 0 ) {

			held = ( held << ( 8 - pending ) ) | ( ( 1u << ( 8 - pending ) ) - 1u );
			pending = 8;

		}

		if ( !closes && one.table != JPEG_TOOLS_RAW ) {

			int32_t at = one.table * JPEG_TOOLS_SYMBOLS + one.symbol;

			held = ( held << lengths [ at ] ) | codes [ at ];
			pending += lengths [ at ];

		}

		if ( !closes ) {

			held = ( held << one.count ) | one.bits;
			pending += one.count;

		}

		for ( ; pending >= 8; pending -= 8 ) {

			uint8_t byte = static_cast < uint8_t > ( held >> ( pending - 8 ) );

			image::put8 ( into, byte );

			if ( byte == 0xFF )
				image::put8 ( into, 0 );

		}

		if ( closes && !last )
			image::put_be16 ( into, 0xFFD0u + static_cast < uint32_t > ( restarts++ % 8 ) );

	}

}