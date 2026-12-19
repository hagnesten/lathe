#include "image/png/png.h"
#include "stock/codecs/crc/crc.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool image::png_is ( const uint8_t* data, int64_t size ) {

	const uint8_t signature [ PNG_SIGNATURE_BYTES ] = { 137, 80, 78, 71, 13, 10, 26, 10 };

	return data && size >= PNG_SIGNATURE_BYTES && stock::bytes_equal ( data, signature, PNG_SIGNATURE_BYTES );

}

uint32_t image::png_load32 ( const uint8_t* at ) {

	return static_cast < uint32_t > ( at [ 0 ] ) << 24 | static_cast < uint32_t > ( at [ 1 ] ) << 16 | static_cast < uint32_t > ( at [ 2 ] ) << 8 | at [ 3 ];

}

void image::png_store32 ( stock::list < uint8_t >& out, uint32_t value ) {

	out.push ( static_cast < uint8_t > ( value >> 24 ) );
	out.push ( static_cast < uint8_t > ( value >> 16 ) );
	out.push ( static_cast < uint8_t > ( value >> 8 ) );
	out.push ( static_cast < uint8_t > ( value ) );

}

uint8_t image::png_paeth ( uint8_t left, uint8_t up, uint8_t corner ) {

	int32_t guess = static_cast < int32_t > ( left ) + up - corner;
	int32_t to_left = stock::abs ( guess - left );
	int32_t to_up = stock::abs ( guess - up );
	int32_t to_corner = stock::abs ( guess - corner );

	if ( to_left <= to_up && to_left <= to_corner )
		return left;

	return to_up <= to_corner ? up : corner;

}

bool image::png_unfilter ( uint8_t kind, uint8_t* row, const uint8_t* prior, int64_t bytes, int32_t step ) {

	for ( int64_t i = 0; i < bytes; i++ ) {

		uint8_t left = i >= step ? row [ i - step ] : 0;
		uint8_t up = prior [ i ];
		uint8_t corner = i >= step ? prior [ i - step ] : 0;

		switch ( kind ) {

			case 0: break;
			case 1: row [ i ] = static_cast < uint8_t > ( row [ i ] + left ); break;
			case 2: row [ i ] = static_cast < uint8_t > ( row [ i ] + up ); break;
			case 3: row [ i ] = static_cast < uint8_t > ( row [ i ] + ( ( static_cast < int32_t > ( left ) + up ) >> 1 ) ); break;
			case 4: row [ i ] = static_cast < uint8_t > ( row [ i ] + png_paeth ( left, up, corner ) ); break;
			default: return false;

		}

	}

	return true;

}

int32_t image::png_sample ( const uint8_t* row, int32_t index, int32_t depth ) {

	int64_t bit = static_cast < int64_t > ( index ) * depth;
	int32_t shift = 8 - depth - static_cast < int32_t > ( bit % 8 );

	return ( row [ bit / 8 ] >> shift ) & ( ( 1 << depth ) - 1 );

}

void image::png_put ( const png_header& header, const uint8_t* row, int32_t index, picture& into, int32_t x, int32_t y ) {

	int32_t values [ 4 ] = { };
	int32_t count = header.channels;
	bool wide = header.depth == 16;

	for ( int32_t c = 0; c < count; c++ ) {

		if ( wide )
			values [ c ] = static_cast < int32_t > ( row [ ( index * count + c ) * 2 ] ) << 8 | row [ ( index * count + c ) * 2 + 1 ];
		else if ( header.depth == 8 )
			values [ c ] = row [ index * count + c ];
		else
			values [ c ] = png_sample ( row, index, header.depth );

	}

	int32_t out [ 4 ] = { };
	int32_t made = 0;
	int32_t full = wide ? 65535 : 255;

	if ( header.color == 3 ) {

		int32_t at = values [ 0 ] < header.palette_count ? values [ 0 ] : 0;

		for ( int32_t c = 0; c < into.channels ( ); c++ )
			out [ made++ ] = header.palette [ at ] [ c ];

	} else {

		bool keyed = false;

		if ( header.keyed )
			keyed = header.color == 0 ? values [ 0 ] == header.key [ 0 ] : values [ 0 ] == header.key [ 0 ] && values [ 1 ] == header.key [ 1 ] && values [ 2 ] == header.key [ 2 ];

		for ( int32_t c = 0; c < count; c++ )
			out [ made++ ] = header.depth < 8 ? values [ c ] * 255 / ( ( 1 << header.depth ) - 1 ) : values [ c ];

		if ( header.keyed )
			out [ made++ ] = keyed ? 0 : full;

	}

	uint8_t* target = into.row ( y ) + static_cast < int64_t > ( x ) * into.pixel_bytes ( );

	for ( int32_t c = 0; c < made && c < into.channels ( ); c++ ) {

		if ( wide )
			store16 ( target + c * 2, static_cast < uint16_t > ( out [ c ] ) );
		else
			target [ c ] = static_cast < uint8_t > ( out [ c ] );

	}

}

image::status image::png_take ( png_header& header, const uint8_t* name, const uint8_t* body, uint32_t length ) {

	if ( stock::bytes_equal ( name, "IHDR", 4 ) ) {

		if ( length != 13 || body [ 10 ] != 0 || body [ 11 ] != 0 || body [ 12 ] > 1 )
			return status::BAD_HEADER;

		header.width = static_cast < int32_t > ( png_load32 ( body ) );
		header.height = static_cast < int32_t > ( png_load32 ( body + 4 ) );
		header.depth = body [ 8 ];
		header.color = body [ 9 ];
		header.interlace = body [ 12 ];

		bool allowed = false;
		int32_t d = header.depth;

		switch ( header.color ) {

			case 0: allowed = d == 1 || d == 2 || d == 4 || d == 8 || d == 16; header.channels = 1; break;
			case 2: allowed = d == 8 || d == 16; header.channels = 3; break;
			case 3: allowed = d == 1 || d == 2 || d == 4 || d == 8; header.channels = 1; break;
			case 4: allowed = d == 8 || d == 16; header.channels = 2; break;
			case 6: allowed = d == 8 || d == 16; header.channels = 4; break;
			default: break;

		}

		if ( !allowed || header.width <= 0 || header.height <= 0 ) {

			header.channels = 0;

			return status::BAD_HEADER;

		}

		if ( !size_allowed ( header.width, header.height ) )
			return status::TOO_LARGE;

	} else if ( stock::bytes_equal ( name, "PLTE", 4 ) ) {

		if ( length % 3 != 0 || length / 3 > 256 )
			return status::BAD_DATA;

		header.palette_count = static_cast < int32_t > ( length / 3 );

		for ( int32_t i = 0; i < header.palette_count; i++ ) {

			for ( int32_t c = 0; c < 3; c++ )
				header.palette [ i ] [ c ] = body [ i * 3 + c ];

			header.palette [ i ] [ 3 ] = 255;

		}

	} else if ( stock::bytes_equal ( name, "tRNS", 4 ) ) {

		if ( header.color == 3 ) {

			for ( uint32_t i = 0; i < length && i < 256; i++ ) {

				header.palette [ i ] [ 3 ] = body [ i ];
				header.palette_alpha = header.palette_alpha || body [ i ] != 255;

			}

		} else if ( header.color == 0 && length >= 2 ) {

			header.keyed = true;
			header.key [ 0 ] = static_cast < uint16_t > ( body [ 0 ] << 8 | body [ 1 ] );

		} else if ( header.color == 2 && length >= 6 ) {

			header.keyed = true;

			for ( int32_t c = 0; c < 3; c++ )
				header.key [ c ] = static_cast < uint16_t > ( body [ c * 2 ] << 8 | body [ c * 2 + 1 ] );

		}

	} else if ( stock::bytes_equal ( name, "gAMA", 4 ) ) {

		header.linear = length == 4 && png_load32 ( body ) == 100000;

	}

	return status::OK;

}

image::status image::png_read ( const uint8_t* data, int64_t size, picture& into ) {

	if ( !png_is ( data, size ) )
		return status::NOT_THIS_FORMAT;

	png_header header;
	stock::list < uint8_t > packed;
	bool ended = false;
	int64_t at = PNG_SIGNATURE_BYTES;

	while ( at + 12 <= size ) {

		uint32_t length = png_load32 ( data + at );
		const uint8_t* name = data + at + 4;
		const uint8_t* body = data + at + 8;

		if ( length > PNG_CHUNK_MOST || static_cast < int64_t > ( length ) > size - at - 12 )
			return status::TRUNCATED;

		if ( stock::crc32 ( name, static_cast < int64_t > ( length ) + 4 ) != png_load32 ( body + length ) )
			return status::BAD_CHECKSUM;

		status taken = png_take ( header, name, body, length );

		if ( taken != status::OK )
			return taken;

		if ( stock::bytes_equal ( name, "IDAT", 4 ) ) {

			packed.add ( body, static_cast < int32_t > ( length ) );

		} else if ( stock::bytes_equal ( name, "IEND", 4 ) ) {

			ended = true;

			break;

		}

		at += 12 + static_cast < int64_t > ( length );

	}

	if ( header.channels == 0 )
		return status::BAD_HEADER;

	if ( !ended || packed.empty ( ) || ( header.color == 3 && header.palette_count == 0 ) )
		return status::TRUNCATED;

	return png_unpack ( header, packed, header.width, header.height, into );

}

image::status image::png_unpack ( const png_header& header, const stock::list < uint8_t >& packed, int32_t width, int32_t height, picture& into ) {

	stock::list < uint8_t > raw;

	if ( width <= 0 || height <= 0 || header.channels == 0 )
		return status::BAD_HEADER;

	if ( stock::inflate_zlib ( packed.data ( ), packed.count ( ), raw ) != stock::inflate_error::NONE )
		return status::BAD_DATA;

	int32_t out_channels = header.color == 3 ? ( header.palette_alpha ? 4 : 3 ) : header.channels + ( header.keyed ? 1 : 0 );
	sample kind = header.depth == 16 && header.color != 3 ? sample::BITS16 : sample::BITS8;

	if ( !into.create ( width, height, layout_make ( out_channels, kind ) ) )
		return status::NO_MEMORY;

	into.srgb = !header.linear;
	into.premultiplied = false;

	const int32_t passes [ 7 ] [ 4 ] = { { 0, 0, 8, 8 }, { 4, 0, 8, 8 }, { 0, 4, 4, 8 }, { 2, 0, 4, 4 }, { 0, 2, 2, 4 }, { 1, 0, 2, 2 }, { 0, 1, 1, 2 } };
	const int32_t single [ 1 ] [ 4 ] = { { 0, 0, 1, 1 } };
	const int32_t ( *order ) [ 4 ] = header.interlace ? passes : single;
	int32_t pass_count = header.interlace ? 7 : 1;
	int32_t bits = header.channels * header.depth;
	int32_t step = stock::max ( 1, bits / 8 );
	int64_t offset = 0;
	stock::list < uint8_t > zero;

	for ( int32_t p = 0; p < pass_count; p++ ) {

		int32_t pass_width = ( width - order [ p ] [ 0 ] + order [ p ] [ 2 ] - 1 ) / order [ p ] [ 2 ];
		int32_t pass_height = ( height - order [ p ] [ 1 ] + order [ p ] [ 3 ] - 1 ) / order [ p ] [ 3 ];

		if ( pass_width <= 0 || pass_height <= 0 )
			continue;

		int64_t row_bytes = ( static_cast < int64_t > ( pass_width ) * bits + 7 ) / 8;
		const uint8_t* prior = nullptr;

		zero.fill ( static_cast < int32_t > ( row_bytes ), 0 );

		for ( int32_t j = 0; j < pass_height; j++ ) {

			if ( offset + 1 + row_bytes > raw.count ( ) )
				return status::TRUNCATED;

			uint8_t* row = raw.data ( ) + offset + 1;

			if ( !png_unfilter ( raw [ static_cast < int32_t > ( offset ) ], row, prior ? prior : zero.data ( ), row_bytes, step ) )
				return status::BAD_DATA;

			for ( int32_t i = 0; i < pass_width; i++ )
				png_put ( header, row, i, into, order [ p ] [ 0 ] + i * order [ p ] [ 2 ], order [ p ] [ 1 ] + j * order [ p ] [ 3 ] );

			prior = row;
			offset += 1 + row_bytes;

		}

	}

	return status::OK;

}

void image::png_chunk ( stock::list < uint8_t >& out, const char* name, const uint8_t* data, int64_t size ) {

	png_store32 ( out, static_cast < uint32_t > ( size ) );

	int32_t start = out.count ( );

	out.add ( reinterpret_cast < const uint8_t* > ( name ), 4 );

	if ( size > 0 )
		out.add ( data, static_cast < int32_t > ( size ) );

	png_store32 ( out, stock::crc32 ( out.data ( ) + start, size + 4 ) );

}

void image::png_filter ( const uint8_t* first, int64_t stride, int32_t width, int32_t height, int32_t step, bool wide, stock::list < uint8_t >& raw ) {

	int64_t row_bytes = static_cast < int64_t > ( width ) * step;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > previous;
	stock::list < uint8_t > trial;
	stock::list < uint8_t > best;

	raw.clear ( );
	plain.fill ( static_cast < int32_t > ( row_bytes ), 0 );
	previous.fill ( static_cast < int32_t > ( row_bytes ), 0 );
	trial.fill ( static_cast < int32_t > ( row_bytes ), 0 );
	best.fill ( static_cast < int32_t > ( row_bytes ), 0 );
	raw.reserve ( static_cast < int32_t > ( ( row_bytes + 1 ) * height ) );

	for ( int32_t y = 0; y < height; y++ ) {

		const uint8_t* source = first + static_cast < int64_t > ( y ) * stride;

		for ( int64_t i = 0; i < row_bytes; i++ )
			plain [ static_cast < int32_t > ( i ) ] = wide ? source [ i ^ 1 ] : source [ i ];

		int64_t best_cost = -1;
		uint8_t best_kind = 0;

		for ( uint8_t kind = 0; kind < 5; kind++ ) {

			int64_t cost = 0;

			for ( int64_t i = 0; i < row_bytes; i++ ) {

				uint8_t left = i >= step ? plain [ static_cast < int32_t > ( i - step ) ] : 0;
				uint8_t up = previous [ static_cast < int32_t > ( i ) ];
				uint8_t corner = i >= step ? previous [ static_cast < int32_t > ( i - step ) ] : 0;
				uint8_t value = plain [ static_cast < int32_t > ( i ) ];
				uint8_t guess = kind == 0 ? 0 : kind == 1 ? left : kind == 2 ? up : kind == 3 ? static_cast < uint8_t > ( ( static_cast < int32_t > ( left ) + up ) >> 1 ) : png_paeth ( left, up, corner );
				uint8_t out = static_cast < uint8_t > ( value - guess );

				trial [ static_cast < int32_t > ( i ) ] = out;
				cost += out < 128 ? out : 256 - out;

			}

			if ( best_cost < 0 || cost < best_cost ) {

				best_cost = cost;
				best_kind = kind;
				stock::bytes_copy ( best.data ( ), trial.data ( ), row_bytes );

			}

		}

		raw.push ( best_kind );
		raw.add ( best.data ( ), static_cast < int32_t > ( row_bytes ) );
		stock::bytes_copy ( previous.data ( ), plain.data ( ), row_bytes );

	}

}

bool image::png_pack ( const stock::list < uint8_t >& raw, stock::list < uint8_t >& packed ) {

	return stock::deflate_zlib ( raw.data ( ), raw.count ( ), packed, raw.count ( ) > PNG_PACK_FAST ? stock::deflate_level::FAST : stock::deflate_level::THOROUGH );

}

bool image::png_write ( const picture& from, stock::list < uint8_t >& into ) {

	into.clear ( );

	if ( from.empty ( ) || layout_sample ( from.form ) == sample::FLOAT32 )
		return false;

	int32_t channels = from.channels ( );
	bool wide = layout_sample ( from.form ) == sample::BITS16;
	const uint8_t colors [ 5 ] = { 0, 0, 4, 2, 6 };
	stock::list < uint8_t > raw;
	stock::list < uint8_t > packed;

	png_filter ( from.row ( 0 ), from.row_bytes ( ), from.width, from.height, from.pixel_bytes ( ), wide, raw );

	if ( !png_pack ( raw, packed ) )
		return false;

	const uint8_t signature [ PNG_SIGNATURE_BYTES ] = { 137, 80, 78, 71, 13, 10, 26, 10 };
	stock::list < uint8_t > head;

	png_store32 ( head, static_cast < uint32_t > ( from.width ) );
	png_store32 ( head, static_cast < uint32_t > ( from.height ) );
	head.push ( static_cast < uint8_t > ( wide ? 16 : 8 ) );
	head.push ( colors [ channels ] );
	head.push ( 0 );
	head.push ( 0 );
	head.push ( 0 );
	into.add ( signature, PNG_SIGNATURE_BYTES );
	png_chunk ( into, "IHDR", head.data ( ), head.count ( ) );

	if ( from.srgb ) {

		const uint8_t intent = 0;

		png_chunk ( into, "sRGB", &intent, 1 );

	} else {

		stock::list < uint8_t > gamma;

		png_store32 ( gamma, 100000 );
		png_chunk ( into, "gAMA", gamma.data ( ), gamma.count ( ) );

	}

	png_chunk ( into, "IDAT", packed.data ( ), packed.count ( ) );
	png_chunk ( into, "IEND", nullptr, 0 );

	return true;

}