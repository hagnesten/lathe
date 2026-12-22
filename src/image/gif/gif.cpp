#include "image/gif/gif.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

bool image::gif_is ( const uint8_t* bytes, int64_t size ) {

	return size >= 6 && ( stock::bytes_equal ( bytes, "GIF87a", 6 ) || stock::bytes_equal ( bytes, "GIF89a", 6 ) );

}

bool image::gif_read ( const uint8_t* bytes, int64_t size, aseprite_file& out, stock::text& why ) {

	out = aseprite_file ( );

	if ( !gif_is ( bytes, size ) || size < GIF_HEAD )
		return aseprite_fail ( 0, "this is not a GIF file", why );

	aseprite_reader in;

	in.bytes = bytes;
	in.at = 6;
	in.end = size;
	out.width = in.word ( );
	out.height = in.word ( );

	int32_t flags = in.byte ( );

	in.skip ( 2 );

	const uint8_t* shared = bytes + in.at;
	int32_t shared_colors = ( flags & 0x80 ) != 0 ? 2 << ( flags & 7 ) : 0;

	in.skip ( shared_colors * 3 );

	if ( in.short_read )
		return aseprite_fail ( in.at, "the file ends inside its palette", why );

	if ( out.width == 0 || out.height == 0 || out.width > ASEPRITE_SIDE_MOST || out.height > ASEPRITE_SIDE_MOST || static_cast < int64_t > ( out.width ) * out.height > ASEPRITE_PIXELS_MOST )
		return aseprite_fail ( 6, "the canvas is empty or larger than Lathe reads", why );

	aseprite_layer layer;

	layer.name = stock::text ( "Frames" );
	layer.flags = ASEPRITE_LAYER_VISIBLE;
	out.layers.push ( layer );

	int32_t canvas_bytes = out.width * out.height * 4;
	stock::list < uint8_t > canvas;
	stock::list < uint8_t > before;
	stock::list < uint8_t > packed;
	gif_control control;

	canvas.fill ( canvas_bytes, 0 );

	while ( true ) {

		int64_t start = in.at;
		uint8_t kind = in.byte ( );

		if ( in.short_read )
			return aseprite_fail ( start, "the file ends before its trailer", why );

		if ( kind == 0x3B )
			break;

		if ( kind == 0x21 ) {

			uint8_t label = in.byte ( );

			if ( !gif_blocks ( in, packed ) )
				return aseprite_fail ( start, "an extension runs past the end of the file", why );

			if ( label == 0xF9 && packed.count ( ) >= 4 ) {

				control.dispose = ( packed [ 0 ] >> 2 ) & 7;
				control.delay = packed [ 1 ] | ( packed [ 2 ] << 8 );
				control.transparent = ( packed [ 0 ] & 1 ) != 0 ? packed [ 3 ] : -1;

			}

			continue;

		}

		if ( kind != 0x2C )
			return aseprite_fail ( start, "there is neither a frame, an extension nor the trailer here", why );

		gif_frame frame;

		frame.x = in.word ( );
		frame.y = in.word ( );
		frame.width = in.word ( );
		frame.height = in.word ( );
		flags = in.byte ( );
		frame.interlaced = ( flags & 0x40 ) != 0;
		frame.palette = ( flags & 0x80 ) != 0 ? bytes + in.at : shared;
		frame.colors = ( flags & 0x80 ) != 0 ? 2 << ( flags & 7 ) : shared_colors;

		if ( ( flags & 0x80 ) != 0 )
			in.skip ( frame.colors * 3 );

		int32_t least = in.byte ( );

		if ( in.short_read || !gif_blocks ( in, packed ) )
			return aseprite_fail ( start, "a frame runs past the end of the file", why );

		if ( frame.x + frame.width > out.width || frame.y + frame.height > out.height )
			return aseprite_fail ( start, "a frame lies outside the canvas", why );

		if ( least < 2 || least > 8 || !gif_unpack ( packed.data ( ), packed.count ( ), least, frame.indices, frame.width * frame.height ) )
			return aseprite_fail ( start, "a frame's pixels do not unpack", why );

		if ( out.frames.count ( ) >= ASEPRITE_FRAMES_MOST || static_cast < int64_t > ( out.frames.count ( ) + 1 ) * canvas_bytes > ASEPRITE_BYTES_MOST )
			return aseprite_fail ( start, "the animation is longer than Lathe reads", why );

		if ( control.dispose == GIF_RESTORE )
			before = canvas;

		gif_draw ( frame, control, out.width, out.height, canvas );

		aseprite_cel cel;
		aseprite_frame shown;

		cel.frame = out.frames.count ( );
		cel.width = out.width;
		cel.height = out.height;
		cel.data = canvas;
		shown.duration = ( control.delay < GIF_DELAY_LEAST ? GIF_DELAY_USUAL : control.delay ) * 10;
		shown.first_cel = out.cels.count ( );
		shown.cel_count = 1;
		out.cels.push ( stock::move ( cel ) );
		out.frames.push ( shown );

		if ( control.dispose == GIF_CLEAR )
			gif_clear ( frame, out.width, out.height, canvas );

		if ( control.dispose == GIF_RESTORE )
			canvas = before;

		control = gif_control ( );

	}

	return !out.frames.empty ( ) || aseprite_fail ( in.at, "the file holds no frames", why );

}

bool image::gif_blocks ( aseprite_reader& in, stock::list < uint8_t >& out ) {

	out.clear ( );

	while ( true ) {

		int32_t length = in.byte ( );

		if ( in.short_read || !in.has ( length ) )
			return false;

		if ( length == 0 )
			return true;

		out.add ( in.bytes + in.at, length );
		in.skip ( length );

	}

}

bool image::gif_unpack ( const uint8_t* from, int32_t size, int32_t least, stock::list < uint8_t >& out, int32_t wanted ) {

	int32_t starts [ GIF_CODES ];
	int32_t lengths [ GIF_CODES ];
	int32_t clear = 1 << least;
	int32_t next = clear + 2;
	int32_t bits = least + 1;
	int32_t held_bits = 0;
	int32_t last_start = -1;
	int32_t last_length = 0;
	int32_t at = 0;
	uint32_t held = 0;

	out.clear ( );
	out.reserve ( stock::min ( wanted, size * 64 ) );

	while ( out.count ( ) < wanted ) {

		for ( ; held_bits < bits; held_bits += 8 ) {

			if ( at >= size )
				return false;

			held |= static_cast < uint32_t > ( from [ at++ ] ) << held_bits;

		}

		int32_t code = static_cast < int32_t > ( held & ( ( 1u << bits ) - 1u ) );

		held >>= bits;
		held_bits -= bits;

		if ( code == clear ) {

			next = clear + 2;
			bits = least + 1;
			last_start = -1;

			continue;

		}

		if ( code == clear + 1 || code > next || ( code == next && last_start < 0 ) )
			return false;

		int32_t begins = out.count ( );

		if ( code < clear ) {

			out.push ( static_cast < uint8_t > ( code ) );

		} else {

			bool fresh = code == next;
			int32_t source = fresh ? last_start : starts [ code ];
			int32_t length = fresh ? last_length + 1 : lengths [ code ];

			for ( int32_t i = 0; i < length && out.count ( ) < wanted; i++ )
				out.push ( static_cast < uint8_t > ( out [ source + i ] ) );

		}

		if ( last_start >= 0 && next < GIF_CODES ) {

			starts [ next ] = last_start;
			lengths [ next ] = last_length + 1;
			next++;

			if ( next == 1 << bits && bits < GIF_CODE_BITS_MOST )
				bits++;

		}

		last_start = begins;
		last_length = out.count ( ) - begins;

	}

	return true;

}

int32_t image::gif_row ( const gif_frame& frame, int32_t stored ) {

	const int32_t firsts [ 4 ] = { 0, 4, 2, 1 };
	const int32_t steps [ 4 ] = { 8, 8, 4, 2 };

	for ( int32_t pass = 0; frame.interlaced && pass < 4; pass++ ) {

		int32_t rows = ( frame.height - firsts [ pass ] + steps [ pass ] - 1 ) / steps [ pass ];

		if ( stored < rows )
			return firsts [ pass ] + stored * steps [ pass ];

		stored -= rows;

	}

	return stored;

}

void image::gif_draw ( const gif_frame& frame, const gif_control& control, int32_t width, int32_t height, stock::list < uint8_t >& canvas ) {

	for ( int32_t i = 0; i < frame.indices.count ( ); i++ ) {

		int32_t index = frame.indices [ i ];

		if ( index == control.transparent || index >= frame.colors )
			continue;

		int32_t row = frame.y + gif_row ( frame, i / frame.width );
		uint8_t* pixel = canvas.data ( ) + ( static_cast < int64_t > ( row ) * width + frame.x + i % frame.width ) * 4;

		stock::bytes_copy ( pixel, frame.palette + index * 3, 3 );
		pixel [ 3 ] = 255;

	}

}

void image::gif_clear ( const gif_frame& frame, int32_t width, int32_t height, stock::list < uint8_t >& canvas ) {

	for ( int32_t y = frame.y; y < frame.y + frame.height; y++ )
		stock::bytes_zero ( canvas.data ( ) + ( static_cast < int64_t > ( y ) * width + frame.x ) * 4, static_cast < int64_t > ( frame.width ) * 4 );

}