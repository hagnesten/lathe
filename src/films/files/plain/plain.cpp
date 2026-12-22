#include "films/files/plain/plain.h"
#include "films/files/reel/reel.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

bool films::plain_is ( const uint8_t* bytes, int64_t size ) {

	return size >= 10 && stock::bytes_equal ( bytes, "YUV4MPEG2 ", 10 );

}

bool films::plain_line ( const sound::supply& from, int64_t at, stock::text& out ) {

	uint8_t bytes [ PLAIN_LINE_MOST ];
	int64_t got = 0;

	if ( from.read_at ( at, bytes, PLAIN_LINE_MOST, got ) != os::file_error::NONE )
		return false;

	for ( int32_t i = 0; i < got; i++ ) {

		if ( bytes [ i ] != '\n' )
			continue;

		out = stock::text ( reinterpret_cast < const char* > ( bytes ), i );
		return true;

	}

	return false;

}

bool films::plain_color ( const stock::text& word, plain_reader& to ) {

	int32_t deep = word.find ( "p1" );
	stock::text kind = deep > 0 ? word.part ( 0, deep ) : word;

	to.deep = deep > 0 ? 2 : 1;
	to.down = word.ends ( "p12" ) ? 4 : deep > 0 ? 2 : 0;
	to.shape.alpha = kind == "444alpha";
	to.shape.chroma = kind.starts ( "420" ) ? frame_chroma::HALF : kind == "422" ? frame_chroma::HALF_WIDE : kind == "444" || to.shape.alpha ? frame_chroma::FULL : frame_chroma::NONE;

	return ( to.shape.chroma != frame_chroma::NONE || kind == "mono" ) && ( deep < 0 || word.ends ( "p10" ) || word.ends ( "p12" ) );

}

bool films::plain_open ( plain_reader& to, const sound::supply& from, stock::text& why ) {

	stock::text line;
	stock::text color ( "420" );
	int64_t whole = 0;

	to = plain_reader ( );

	if ( from.size ( whole ) != os::file_error::NONE || !plain_line ( from, 0, line ) || !line.starts ( "YUV4MPEG2 " ) ) {

		why = stock::text ( "it is no Y4M film" );
		return false;

	}

	to.first = line.size ( ) + 1;
	to.shape.matrix = frame_matrix::BT601;

	for ( int32_t at = 0; at < line.size ( ); ) {

		int32_t end = line.find ( " ", at );

		if ( end < 0 )
			end = line.size ( );

		stock::text word = line.part ( at + 1, stock::max ( end - at - 1, 0 ) );
		char kind = line [ at ];
		int64_t first = 0;
		stock::scanned read = stock::scan_number ( word.get ( ), word.size ( ), first );

		at = end + 1;

		if ( kind == 'W' && read.fine && first > 0 && first <= FRAME_SIDE_MOST )
			to.shape.width = static_cast < int32_t > ( first );

		if ( kind == 'H' && read.fine && first > 0 && first <= FRAME_SIDE_MOST )
			to.shape.height = static_cast < int32_t > ( first );

		if ( kind == 'C' )
			color = word;

		if ( kind == 'X' && word == "COLORRANGE=FULL" )
			to.shape.wide = true;

		if ( kind == 'I' && word != "p" && word != "?" ) {

			why = stock::text ( "its pictures are woven of two halves; Lathe reads whole ones" );
			return false;

		}

		if ( kind == 'F' ) {

			int64_t second = 0;
			int32_t colon = word.find ( ":" );
			stock::scanned other = stock::scan_number ( word.get ( ) + colon + 1, word.size ( ) - colon - 1, second );

			if ( colon > 0 && read.fine && other.fine && first > 0 && first <= REEL_RATE_MOST && second > 0 && second <= REEL_RATE_MOST ) {

				to.rate = static_cast < uint32_t > ( first );
				to.per = static_cast < uint32_t > ( second );

			}

		}

	}

	if ( to.shape.height >= 720 )
		to.shape.matrix = frame_matrix::BT709;

	if ( !plain_color ( color, to ) || !frame_shape_fine ( to.shape ) ) {

		why = stock::writer ( ).add ( "its pictures are " ).number ( to.shape.width ).add ( " by " ).number ( to.shape.height ).add ( " in colors " ).add ( color ).add ( ", which Lathe does not read" ).take ( );
		return false;

	}

	for ( int32_t p = 0; p < FRAME_PLANES; p++ ) {

		int32_t width = 0;
		int32_t height = 0;

		frame_plane_size ( to.shape, p, width, height );
		to.each += static_cast < int64_t > ( width ) * height * to.deep;

	}

	if ( !plain_line ( from, to.first, line ) || !line.starts ( "FRAME" ) ) {

		why = stock::text ( "it holds no pictures" );
		return false;

	}

	to.first += line.size ( ) + 1;
	to.each += line.size ( ) + 1;
	to.frames = static_cast < int32_t > ( stock::clamp ( ( whole - to.first + line.size ( ) + 1 ) / to.each, 0ll, static_cast < int64_t > ( REEL_FRAMES_MOST ) ) );

	if ( to.frames > 0 )
		return true;

	why = stock::text ( "it is cut short" );

	return false;

}

bool films::plain_read ( plain_reader& of, const sound::supply& from, int32_t which, frame& out, stock::text& why ) {

	int64_t at = of.first + stock::clamp ( which, 0, of.frames - 1 ) * of.each;

	if ( !frame_shape_same ( out.shape, of.shape ) && !frame_make ( out, of.shape ) )
		return false;

	out.opaque = !of.shape.alpha;
	out.time = static_cast < double > ( which ) * of.per / of.rate;

	for ( frame_plane& plane : out.planes ) {

		int64_t size = static_cast < int64_t > ( plane.bytes.count ( ) ) * of.deep;

		if ( !reel_take ( from, at, size, of.bytes ) ) {

			why = stock::writer ( ).add ( "frame " ).number ( which ).add ( " cannot be read" ).take ( );
			return false;

		}

		if ( of.deep == 1 )
			stock::bytes_copy ( plane.bytes.data ( ), of.bytes.data ( ), size );

		for ( int32_t i = 0; of.deep == 2 && i < plane.bytes.count ( ); i++ )
			plane.bytes [ i ] = static_cast < uint8_t > ( stock::min ( stock::read_le16 ( of.bytes.data ( ) + i * 2 ) >> of.down, 255 ) );

		at += size;

	}

	return true;

}