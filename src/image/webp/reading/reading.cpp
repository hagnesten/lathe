#include "image/webp/reading/reading.h"
#include "image/webp/lossless/lossless.h"
#include "image/webp/lossy/lossy.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool image::webp_chunk::is ( const char* name ) const {

	return stock::bytes_equal ( kind, name, 4 );

}

bool image::webp_is ( const uint8_t* bytes, int64_t size ) {

	return size >= WEBP_HEAD && stock::bytes_equal ( bytes, "RIFF", 4 ) && stock::bytes_equal ( bytes + 8, "WEBP", 4 );

}

bool image::webp_moves ( const uint8_t* bytes, int64_t size ) {

	return webp_is ( bytes, size ) && size > WEBP_HEAD + WEBP_CHUNK_HEAD && stock::bytes_equal ( bytes + WEBP_HEAD, "VP8X", 4 ) && ( bytes [ WEBP_HEAD + WEBP_CHUNK_HEAD ] & WEBP_MOVES ) != 0;

}

image::status image::webp_read ( const uint8_t* bytes, int64_t size, picture& into ) {

	into.reset ( );

	if ( !webp_is ( bytes, size ) )
		return status::NOT_THIS_FORMAT;

	if ( stock::read_le32 ( bytes + 4 ) > static_cast < uint64_t > ( size - 8 ) )
		return status::TRUNCATED;

	return webp_picture ( bytes + WEBP_HEAD, size - WEBP_HEAD, into );

}

bool image::webp_frames ( const uint8_t* bytes, int64_t size, aseprite_file& out, stock::text& why ) {

	webp_chunk chunk;
	aseprite_layer layer;
	stock::list < uint8_t > canvas;
	int64_t at = WEBP_HEAD;

	out = aseprite_file ( );

	if ( !webp_moves ( bytes, size ) )
		return aseprite_fail ( 0, "this WebP file is not an animation", why );

	if ( !webp_next ( bytes, size, at, chunk ) || chunk.size < WEBP_CANVAS_CHUNK )
		return aseprite_fail ( WEBP_HEAD, "the file ends inside its canvas size", why );

	out.width = webp_three ( chunk.bytes + 4 ) + 1;
	out.height = webp_three ( chunk.bytes + 7 ) + 1;

	if ( out.width > ASEPRITE_SIDE_MOST || out.height > ASEPRITE_SIDE_MOST || static_cast < int64_t > ( out.width ) * out.height > ASEPRITE_PIXELS_MOST )
		return aseprite_fail ( WEBP_HEAD, "the canvas is larger than Lathe reads", why );

	int32_t canvas_bytes = out.width * out.height * 4;

	layer.name = stock::text ( "Frames" );
	layer.flags = ASEPRITE_LAYER_VISIBLE;
	out.layers.push ( layer );
	canvas.fill ( canvas_bytes, 0 );

	while ( at < size ) {

		int64_t start = at;
		picture read;
		aseprite_cel cel;
		aseprite_frame shown;

		if ( !webp_next ( bytes, size, at, chunk ) )
			return aseprite_fail ( start, "a chunk runs past the end of the file", why );

		if ( !chunk.is ( "ANMF" ) )
			continue;

		if ( chunk.size < WEBP_FRAME_CHUNK )
			return aseprite_fail ( start, "a frame is cut short", why );

		int32_t x = webp_three ( chunk.bytes ) * 2;
		int32_t y = webp_three ( chunk.bytes + 3 ) * 2;
		int32_t wide = webp_three ( chunk.bytes + 6 ) + 1;
		int32_t high = webp_three ( chunk.bytes + 9 ) + 1;
		int32_t flags = chunk.bytes [ 15 ];

		if ( x + wide > out.width || y + high > out.height )
			return aseprite_fail ( start, "a frame lies outside the canvas", why );

		if ( out.frames.count ( ) >= ASEPRITE_FRAMES_MOST || static_cast < int64_t > ( out.frames.count ( ) + 1 ) * canvas_bytes > ASEPRITE_BYTES_MOST )
			return aseprite_fail ( start, "the animation is longer than Lathe reads", why );

		status found = webp_picture ( chunk.bytes + WEBP_FRAME_CHUNK, chunk.size - WEBP_FRAME_CHUNK, read );

		if ( found != status::OK || read.width != wide || read.height != high )
			return aseprite_fail ( start, found != status::OK ? status_name ( found ) : "a frame's picture is not the size the frame says", why );

		webp_draw ( read, x, y, ( flags & WEBP_REPLACES ) != 0, out.width, canvas.data ( ) );
		shown.duration = stock::max ( webp_three ( chunk.bytes + 12 ), 1 );
		shown.first_cel = out.cels.count ( );
		shown.cel_count = 1;
		cel.frame = out.frames.count ( );
		cel.width = out.width;
		cel.height = out.height;
		cel.data = canvas;
		out.cels.push ( stock::move ( cel ) );
		out.frames.push ( shown );

		for ( int32_t row = y; ( flags & WEBP_CLEARS ) != 0 && row < y + high; row++ )
			stock::bytes_zero ( canvas.data ( ) + ( static_cast < int64_t > ( row ) * out.width + x ) * 4, static_cast < int64_t > ( wide ) * 4 );

	}

	return !out.frames.empty ( ) || aseprite_fail ( at, "the file holds no frames", why );

}

bool image::webp_next ( const uint8_t* bytes, int64_t size, int64_t& at, webp_chunk& out ) {

	if ( size - at < WEBP_CHUNK_HEAD )
		return false;

	out.kind = bytes + at;
	out.size = stock::read_le32 ( bytes + at + 4 );
	out.bytes = bytes + at + WEBP_CHUNK_HEAD;

	if ( out.size > size - at - WEBP_CHUNK_HEAD )
		return false;

	at = stock::min ( at + WEBP_CHUNK_HEAD + out.size + ( out.size & 1 ), size );

	return true;

}

int32_t image::webp_three ( const uint8_t* bytes ) {

	return bytes [ 0 ] | bytes [ 1 ] << 8 | bytes [ 2 ] << 16;

}

image::status image::webp_picture ( const uint8_t* bytes, int64_t size, picture& into ) {

	webp_chunk chunk;
	webp_chunk clear;
	int64_t at = 0;

	while ( at < size ) {

		if ( !webp_next ( bytes, size, at, chunk ) )
			return status::TRUNCATED;

		if ( chunk.is ( "ALPH" ) )
			clear = chunk;

		if ( chunk.is ( "VP8L" ) )
			return webp_still ( chunk.bytes, chunk.size, into );

		if ( !chunk.is ( "VP8 " ) )
			continue;

		picture work;
		status found = webp_lossy_read ( chunk.bytes, chunk.size, work );

		if ( found == status::OK && clear.bytes )
			found = webp_clear_read ( clear, work );

		if ( found == status::OK )
			into = stock::move ( work );

		return found;

	}

	return status::BAD_DATA;

}

image::status image::webp_still ( const uint8_t* bytes, int64_t size, picture& into ) {

	int32_t width = 0;
	int32_t height = 0;
	stock::list < uint32_t > pixels;

	if ( !webp_lossless_size ( bytes, size, width, height ) )
		return status::BAD_HEADER;

	if ( !size_allowed ( width, height ) )
		return status::TOO_LARGE;

	if ( !webp_lossless_unpack ( bytes + WEBP_LOSSLESS_HEAD, size - WEBP_LOSSLESS_HEAD, width, height, pixels ) )
		return status::BAD_DATA;

	if ( !into.create ( width, height, layout::RGBA8 ) )
		return status::NO_MEMORY;

	uint8_t* pixel = into.pixels;

	for ( uint32_t one : pixels ) {

		pixel [ 0 ] = static_cast < uint8_t > ( one >> 16 );
		pixel [ 1 ] = static_cast < uint8_t > ( one >> 8 );
		pixel [ 2 ] = static_cast < uint8_t > ( one );
		pixel [ 3 ] = static_cast < uint8_t > ( one >> 24 );
		pixel += 4;

	}

	return status::OK;

}

image::status image::webp_clear_read ( const webp_chunk& chunk, picture& into ) {

	int32_t count = into.width * into.height;
	stock::list < uint8_t > values;

	if ( chunk.size < 1 || ( chunk.bytes [ 0 ] & 3 ) > 1 )
		return status::BAD_DATA;

	if ( ( chunk.bytes [ 0 ] & 3 ) == 0 ) {

		if ( chunk.size - 1 < count )
			return status::TRUNCATED;

		values.add ( chunk.bytes + 1, count );

	} else {

		stock::list < uint32_t > pixels;

		if ( !webp_lossless_unpack ( chunk.bytes + 1, chunk.size - 1, into.width, into.height, pixels ) )
			return status::BAD_DATA;

		values.reserve ( count );

		for ( uint32_t one : pixels )
			values.push ( static_cast < uint8_t > ( one >> 8 ) );

	}

	webp_clear_undo ( chunk.bytes [ 0 ] >> 2 & 3, into.width, into.height, values.data ( ) );

	for ( int32_t i = 0; i < count; i++ )
		into.pixels [ static_cast < int64_t > ( i ) * 4 + 3 ] = values [ i ];

	return status::OK;

}

void image::webp_clear_undo ( int32_t kind, int32_t width, int32_t height, uint8_t* values ) {

	for ( int32_t i = 1; kind != 0 && i < width * height; i++ ) {

		uint8_t* value = values + i;
		int32_t guess = 0;

		if ( i < width )
			guess = value [ -1 ];
		else if ( i % width == 0 || kind == 2 )
			guess = value [ -width ];
		else if ( kind == 1 )
			guess = value [ -1 ];
		else
			guess = stock::clamp ( value [ -1 ] + value [ -width ] - value [ -width - 1 ], 0, 255 );

		*value = static_cast < uint8_t > ( *value + guess );

	}

}

void image::webp_draw ( const picture& from, int32_t x, int32_t y, bool replaces, int32_t width, uint8_t* canvas ) {

	for ( int32_t row = 0; row < from.height; row++ ) {

		const uint8_t* source = from.row ( row );
		uint8_t* target = canvas + ( static_cast < int64_t > ( y + row ) * width + x ) * 4;

		for ( int32_t i = 0; i < from.width; i++, source += 4, target += 4 ) {

			int32_t over = source [ 3 ];
			int32_t under = target [ 3 ] * ( 255 - over );
			int32_t whole = over * 255 + under;

			if ( replaces || under == 0 ) {

				stock::bytes_copy ( target, source, 4 );

				continue;

			}

			for ( int32_t c = 0; c < 3; c++ )
				target [ c ] = static_cast < uint8_t > ( ( source [ c ] * over * 255 + target [ c ] * under + whole / 2 ) / whole );

			target [ 3 ] = static_cast < uint8_t > ( ( whole + 127 ) / 255 );

		}

	}

}