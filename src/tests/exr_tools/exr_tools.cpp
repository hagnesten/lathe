#include "tests/exr_tools/exr_tools.h"
#include "image/exr/piz/piz.h"
#include "image/output/output.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/strings/text/text.h"

uint32_t tests::exr_value ( int32_t channel, int32_t x, int32_t y, image::exr_sample kind ) {

	uint32_t half = 0x3800u + static_cast < uint32_t > ( ( x * 7 + y * 3 + channel * 101 + ( x * y ) % 5 ) & 1023 );

	if ( ( x / 9 + y / 5 ) % 3 == 0 )
		half = 0x3C00u + static_cast < uint32_t > ( channel );

	if ( kind == image::exr_sample::HALF )
		return half;

	if ( kind == image::exr_sample::UINT32 )
		return static_cast < uint32_t > ( x + y * 256 + channel );

	return ( ( half >> 10 ) - 15 + 127 ) << 23 | ( half & 1023 ) << 13;

}

void tests::exr_put_text ( stock::list < uint8_t >& into, const char* text ) {

	for ( const char* at = text; *at; at++ )
		image::put8 ( into, static_cast < uint8_t > ( *at ) );

	image::put8 ( into, 0 );

}

void tests::exr_put_field ( stock::list < uint8_t >& into, const char* name, const char* kind, int32_t size ) {

	exr_put_text ( into, name );
	exr_put_text ( into, kind );
	image::put_le32 ( into, static_cast < uint32_t > ( size ) );

}

void tests::exr_put_header ( stock::list < uint8_t >& into, const exr_paper& paper, const char* part, int32_t chunks ) {

	stock::list < uint8_t > channels;

	for ( int32_t i = 0; i < paper.channels; i++ ) {

		exr_put_text ( channels, paper.names [ i ] );
		image::put_le32 ( channels, static_cast < uint32_t > ( paper.kinds [ i ] ) );
		image::put_le32 ( channels, 0 );
		image::put_le32 ( channels, 1 );
		image::put_le32 ( channels, 1 );

	}

	image::put8 ( channels, 0 );
	exr_put_field ( into, "channels", "chlist", channels.count ( ) );
	image::put_bytes ( into, channels.data ( ), channels.count ( ) );
	exr_put_field ( into, "compression", "compression", 1 );
	image::put8 ( into, static_cast < uint32_t > ( paper.packing ) );
	exr_put_field ( into, "dataWindow", "box2i", 16 );

	for ( int32_t end : paper.data )
		image::put_le32 ( into, static_cast < uint32_t > ( end ) );

	exr_put_field ( into, "displayWindow", "box2i", 16 );

	for ( int32_t end : paper.shown )
		image::put_le32 ( into, static_cast < uint32_t > ( end ) );

	if ( paper.tile > 0 ) {

		exr_put_field ( into, "tiles", "tiledesc", 9 );
		image::put_le32 ( into, static_cast < uint32_t > ( paper.tile ) );
		image::put_le32 ( into, static_cast < uint32_t > ( paper.tile ) );
		image::put8 ( into, paper.levels ? 1 : 0 );

	}

	if ( part ) {

		int32_t size = stock::length ( part );

		exr_put_field ( into, "type", "string", size );
		image::put_bytes ( into, part, size );
		exr_put_field ( into, "chunkCount", "int", 4 );
		image::put_le32 ( into, static_cast < uint32_t > ( chunks ) );

	}

	image::put8 ( into, 0 );

}

int32_t tests::exr_paper_chunks ( const exr_paper& paper ) {

	const int32_t lines [ 6 ] = { 1, 1, 1, 16, 32, 16 };
	int32_t wide = paper.data [ 2 ] - paper.data [ 0 ] + 1;
	int32_t high = paper.data [ 3 ] - paper.data [ 1 ] + 1;

	if ( paper.tile == 0 )
		return ( high + lines [ static_cast < int32_t > ( paper.packing ) ] - 1 ) / lines [ static_cast < int32_t > ( paper.packing ) ];

	int32_t total = 0;

	while ( true ) {

		total += ( ( wide + paper.tile - 1 ) / paper.tile ) * ( ( high + paper.tile - 1 ) / paper.tile );

		if ( !paper.levels || ( wide == 1 && high == 1 ) )
			return total;

		wide = stock::max ( wide / 2, 1 );
		high = stock::max ( high / 2, 1 );

	}

}

void tests::exr_put_part ( stock::list < uint8_t >& into, const exr_paper& paper, int32_t part, int32_t table, int32_t chunks ) {

	int32_t wide = paper.data [ 2 ] - paper.data [ 0 ] + 1;
	int32_t high = paper.data [ 3 ] - paper.data [ 1 ] + 1;
	int32_t step = paper.tile > 0 ? paper.tile : ( high + chunks - 1 ) / chunks;
	int32_t across = paper.tile > 0 ? paper.tile : wide;
	int32_t level = 0;
	int32_t x = 0;
	int32_t y = 0;

	if ( paper.tile == 0 && paper.packing >= image::exr_packing::ZIP )
		step = paper.packing == image::exr_packing::PIZ ? 32 : 16;

	for ( int32_t i = 0; i < chunks; i++ ) {

		const int32_t box [ 4 ] = { paper.data [ 0 ] + x, paper.data [ 1 ] + y, stock::min ( across, wide - x ), stock::min ( step, high - y ) };
		stock::list < uint8_t > packed;

		stock::write_le64 ( into.data ( ) + table + i * 8, static_cast < uint64_t > ( into.count ( ) ) );

		if ( part >= 0 )
			image::put_le32 ( into, static_cast < uint32_t > ( part ) );

		if ( paper.tile > 0 ) {

			image::put_le32 ( into, static_cast < uint32_t > ( x / paper.tile ) );
			image::put_le32 ( into, static_cast < uint32_t > ( y / paper.tile ) );
			image::put_le32 ( into, static_cast < uint32_t > ( level ) );
			image::put_le32 ( into, static_cast < uint32_t > ( level ) );

		} else {

			image::put_le32 ( into, static_cast < uint32_t > ( box [ 1 ] ) );

		}

		exr_pack ( paper, box, packed );
		image::put_le32 ( into, static_cast < uint32_t > ( packed.count ( ) ) );
		image::put_bytes ( into, packed.data ( ), packed.count ( ) );
		x += across;

		if ( x < wide )
			continue;

		x = 0;
		y += step;

		if ( y < high )
			continue;

		y = 0;
		level++;
		wide = stock::max ( wide / 2, 1 );
		high = stock::max ( high / 2, 1 );

	}

}

void tests::exr_write ( const exr_paper& paper, stock::list < uint8_t >& into ) {

	int32_t chunks = exr_paper_chunks ( paper );

	into.clear ( );
	image::put_le32 ( into, EXR_MAGIC );
	image::put_le32 ( into, 2u | ( paper.tile > 0 ? EXR_TILED : 0u ) );
	exr_put_header ( into, paper, nullptr, 0 );

	int32_t table = into.count ( );

	image::put_zeros ( into, chunks * 8 );
	exr_put_part ( into, paper, -1, table, chunks );

}

void tests::exr_pack ( const exr_paper& paper, const int32_t box [ 4 ], stock::list < uint8_t >& into ) {

	stock::list < uint8_t > raw;
	stock::list < uint8_t > mixed;

	for ( int32_t y = box [ 1 ]; y < box [ 1 ] + box [ 3 ]; y++ )
		for ( int32_t c = 0; c < paper.channels; c++ )
			for ( int32_t x = box [ 0 ]; x < box [ 0 ] + box [ 2 ]; x++ )
				if ( paper.kinds [ c ] == image::exr_sample::HALF )
					image::put_le16 ( raw, exr_value ( c, x, y, paper.kinds [ c ] ) );
				else
					image::put_le32 ( raw, exr_value ( c, x, y, paper.kinds [ c ] ) );

	into.clear ( );

	if ( paper.packing == image::exr_packing::RUNS ) {

		exr_pack_split ( raw, mixed );

		for ( int32_t at = 0; at < mixed.count ( ); ) {

			int32_t same = 1;

			while ( at + same < mixed.count ( ) && same < 128 && mixed [ at + same ] == mixed [ at ] )
				same++;

			image::put8 ( into, same > 1 ? static_cast < uint32_t > ( same - 1 ) : 0xFFu );
			image::put8 ( into, mixed [ at ] );
			at += same;

		}

	} else if ( paper.packing == image::exr_packing::ZIP || paper.packing == image::exr_packing::ZIP_LINE ) {

		exr_pack_split ( raw, mixed );
		stock::deflate_zlib ( mixed.data ( ), mixed.count ( ), into );

	} else if ( paper.packing == image::exr_packing::PXR24 ) {

		exr_pack_differences ( paper, box, mixed );
		stock::deflate_zlib ( mixed.data ( ), mixed.count ( ), into );

	} else if ( paper.packing == image::exr_packing::PIZ ) {

		exr_pack_waves ( paper, box, into );

	}

	if ( into.empty ( ) || into.count ( ) >= raw.count ( ) )
		into = raw;

}

void tests::exr_pack_split ( const stock::list < uint8_t >& raw, stock::list < uint8_t >& into ) {

	for ( int32_t i = 0; i < raw.count ( ); i += 2 )
		into.push ( raw [ i ] );

	for ( int32_t i = 1; i < raw.count ( ); i += 2 )
		into.push ( raw [ i ] );

	for ( int32_t i = into.count ( ) - 1; i > 0; i-- )
		into [ i ] = static_cast < uint8_t > ( into [ i ] - into [ i - 1 ] + 128 );

}

void tests::exr_pack_differences ( const exr_paper& paper, const int32_t box [ 4 ], stock::list < uint8_t >& into ) {

	for ( int32_t y = box [ 1 ]; y < box [ 1 ] + box [ 3 ]; y++ ) {

		for ( int32_t c = 0; c < paper.channels; c++ ) {

			int32_t top = paper.kinds [ c ] == image::exr_sample::HALF ? 8 : 24;
			int32_t bottom = paper.kinds [ c ] == image::exr_sample::FLOAT32 ? 8 : 0;

			for ( int32_t shift = top; shift >= bottom; shift -= 8 ) {

				for ( int32_t x = box [ 0 ]; x < box [ 0 ] + box [ 2 ]; x++ ) {

					uint32_t before = x > box [ 0 ] ? exr_value ( c, x - 1, y, paper.kinds [ c ] ) : 0;

					image::put8 ( into, ( exr_value ( c, x, y, paper.kinds [ c ] ) - before ) >> shift & 255 );

				}

			}

		}

	}

}

void tests::exr_pack_waves ( const exr_paper& paper, const int32_t box [ 4 ], stock::list < uint8_t >& into ) {

	stock::list < uint16_t > values;
	stock::list < uint16_t > places;
	stock::list < uint8_t > used;
	stock::list < uint8_t > packed;
	int32_t next = 1;

	for ( int32_t c = 0; c < paper.channels; c++ ) {

		for ( int32_t y = box [ 1 ]; y < box [ 1 ] + box [ 3 ]; y++ ) {

			for ( int32_t x = box [ 0 ]; x < box [ 0 ] + box [ 2 ]; x++ ) {

				uint32_t value = exr_value ( c, x, y, paper.kinds [ c ] );

				values.push ( static_cast < uint16_t > ( value ) );

				if ( paper.kinds [ c ] != image::exr_sample::HALF )
					values.push ( static_cast < uint16_t > ( value >> 16 ) );

			}

		}

	}

	used.fill ( PIZ_BITMAP, 0 );
	places.fill ( 65536, 0 );

	for ( uint16_t value : values )
		if ( value != 0 )
			used [ value >> 3 ] = static_cast < uint8_t > ( used [ value >> 3 ] | 1 << ( value & 7 ) );

	for ( int32_t i = 1; i < 65536; i++ )
		if ( ( used [ i >> 3 ] >> ( i & 7 ) & 1 ) != 0 )
			places [ i ] = static_cast < uint16_t > ( next++ );

	for ( uint16_t& value : values )
		value = places [ value ];

	uint16_t* channel = values.data ( );

	for ( int32_t c = 0; c < paper.channels; c++ ) {

		int32_t words = paper.kinds [ c ] == image::exr_sample::HALF ? 1 : 2;

		for ( int32_t i = 0; i < words; i++ )
			exr_wave ( channel + i, box [ 2 ], words, box [ 3 ], box [ 2 ] * words, next - 1 < 1 << 14 );

		channel += box [ 2 ] * box [ 3 ] * words;

	}

	exr_pack_symbols ( values, packed );
	image::put_le16 ( into, 0 );
	image::put_le16 ( into, PIZ_BITMAP - 1 );
	image::put_bytes ( into, used.data ( ), PIZ_BITMAP );
	image::put_le32 ( into, static_cast < uint32_t > ( packed.count ( ) ) );
	image::put_bytes ( into, packed.data ( ), packed.count ( ) );

}

void tests::exr_wave ( uint16_t* values, int32_t wide, int32_t across, int32_t high, int32_t down, bool small ) {

	for ( int32_t step = 1; step * 2 <= stock::min ( wide, high ); step *= 2 ) {

		for ( int32_t y = 0; y < high; y += step * 2 ) {

			for ( int32_t x = 0; x < wide; x += step * 2 ) {

				uint16_t* corner = values + y * down + x * across;
				bool right = x + step * 2 <= wide;
				bool below = y + step * 2 <= high;

				if ( right && ( below || ( high & step ) != 0 ) )
					exr_wave_pair ( corner [ 0 ], corner [ step * across ], small );

				if ( right && below )
					exr_wave_pair ( corner [ step * down ], corner [ step * down + step * across ], small );

				if ( below && ( right || ( wide & step ) != 0 ) )
					exr_wave_pair ( corner [ 0 ], corner [ step * down ], small );

				if ( right && below )
					exr_wave_pair ( corner [ step * across ], corner [ step * down + step * across ], small );

			}

		}

	}

}

void tests::exr_wave_pair ( uint16_t& first, uint16_t& second, bool small ) {

	if ( small ) {

		int32_t one = static_cast < int16_t > ( first );
		int32_t two = static_cast < int16_t > ( second );

		first = static_cast < uint16_t > ( ( one + two ) >> 1 );
		second = static_cast < uint16_t > ( one - two );

		return;

	}

	int32_t moved = ( first + 0x8000 ) & 0xFFFF;
	int32_t middle = ( moved + second ) >> 1;
	int32_t change = moved - second;

	first = static_cast < uint16_t > ( change < 0 ? middle + 0x8000 : middle );
	second = static_cast < uint16_t > ( change );

}

void tests::exr_pack_symbols ( const stock::list < uint16_t >& values, stock::list < uint8_t >& into ) {

	stock::list < int32_t > codes;
	int32_t first = 65536;
	int32_t last = 0;
	int32_t count = 1;
	int32_t length = 1;

	codes.fill ( PIZ_SYMBOLS, -1 );

	for ( uint16_t value : values ) {

		codes [ value ] = 0;
		first = stock::min ( first, static_cast < int32_t > ( value ) );
		last = stock::max ( last, value + 1 );

	}

	codes [ last ] = 0;
	count = 0;

	for ( int32_t i = first; i <= last; i++ )
		if ( codes [ i ] == 0 )
			codes [ i ] = count++;

	while ( 1 << length < count )
		length++;

	image::put_le32 ( into, static_cast < uint32_t > ( first ) );
	image::put_le32 ( into, static_cast < uint32_t > ( last ) );
	image::put_zeros ( into, 12 );

	int64_t at = static_cast < int64_t > ( into.count ( ) ) * 8;

	for ( int32_t i = first; i <= last; ) {

		int32_t zeros = 0;

		while ( i + zeros <= last && zeros < 261 && codes [ i + zeros ] < 0 )
			zeros++;

		if ( zeros >= 6 ) {

			exr_put_bits ( into, at, PIZ_LONG_RUN, 6 );
			exr_put_bits ( into, at, static_cast < uint32_t > ( zeros - 6 ), 8 );

		} else if ( zeros >= 2 ) {

			exr_put_bits ( into, at, static_cast < uint32_t > ( PIZ_SHORT_RUN + zeros - 2 ), 6 );

		} else {

			exr_put_bits ( into, at, zeros == 1 ? 0u : static_cast < uint32_t > ( length ), 6 );
			zeros = 1;

		}

		i += zeros;

	}

	at = static_cast < int64_t > ( into.count ( ) ) * 8;

	for ( int32_t i = 0; i < values.count ( ); ) {

		int32_t same = 1;

		while ( i + same < values.count ( ) && same < 256 && values [ i + same ] == values [ i ] )
			same++;

		exr_put_bits ( into, at, static_cast < uint32_t > ( codes [ values [ i ] ] ), length );

		if ( same > 1 ) {

			exr_put_bits ( into, at, static_cast < uint32_t > ( codes [ last ] ), length );
			exr_put_bits ( into, at, static_cast < uint32_t > ( same - 1 ), 8 );

		}

		i += same;

	}

}

void tests::exr_put_bits ( stock::list < uint8_t >& into, int64_t& at, uint32_t value, int32_t count ) {

	for ( int32_t i = count - 1; i >= 0; i-- ) {

		if ( at % 8 == 0 )
			into.push ( 0 );

		into [ into.count ( ) - 1 ] = static_cast < uint8_t > ( into [ into.count ( ) - 1 ] | ( value >> i & 1 ) << ( 7 - at % 8 ) );
		at++;

	}

}