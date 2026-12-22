#include "image/hdr/hdr.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const char image::hdr_signature [ 11 ] = { '#', '?', 'R', 'A', 'D', 'I', 'A', 'N', 'C', 'E', 0 };

image::status image::hdr_read_header ( const uint8_t* data, int64_t size, hdr_header& into ) {

	into = hdr_header ( );

	bool radiance = size >= 10 && stock::bytes_equal ( data, hdr_signature, 10 );
	bool rgbe = size >= 6 && stock::bytes_equal ( data, "#?RGBE", 6 );

	if ( !radiance && !rgbe )
		return size < 10 ? status::TRUNCATED : status::NOT_THIS_FORMAT;

	int64_t at = 0;
	bool blank = false;

	while ( at < size && at < HDR_HEADER_MOST && !blank ) {

		int64_t start = at;

		while ( at < size && data [ at ] != '\n' )
			at++;

		if ( at >= size )
			return status::TRUNCATED;

		int64_t length = at - start;

		at++;
		blank = length == 0;

		if ( length >= 7 && stock::bytes_equal ( data + start, "FORMAT=", 7 ) && !( length == 22 && stock::bytes_equal ( data + start + 7, "32-bit_rle_rgbe", 15 ) ) )
			return status::UNSUPPORTED;

	}

	if ( !blank )
		return status::BAD_HEADER;

	int32_t numbers [ 2 ] = { 0, 0 };
	char signs [ 2 ] = { 0, 0 };
	char axes [ 2 ] = { 0, 0 };

	for ( int32_t part = 0; part < 2; part++ ) {

		while ( at < size && data [ at ] == ' ' )
			at++;

		if ( at + 2 > size )
			return status::TRUNCATED;

		signs [ part ] = static_cast < char > ( data [ at ] );
		axes [ part ] = static_cast < char > ( data [ at + 1 ] );
		at += 2;

		while ( at < size && data [ at ] == ' ' )
			at++;

		int32_t digits = 0;

		while ( at < size && data [ at ] >= '0' && data [ at ] <= '9' && digits < 9 ) {

			numbers [ part ] = numbers [ part ] * 10 + ( data [ at ] - '0' );
			at++;
			digits++;

		}

		if ( digits == 0 )
			return status::BAD_HEADER;

	}

	while ( at < size && data [ at ] != '\n' )
		at++;

	if ( at >= size )
		return status::TRUNCATED;

	if ( axes [ 0 ] != 'Y' || axes [ 1 ] != 'X' || ( signs [ 0 ] != '-' && signs [ 0 ] != '+' ) || ( signs [ 1 ] != '+' && signs [ 1 ] != '-' ) )
		return status::BAD_HEADER;

	if ( signs [ 1 ] != '+' )
		return status::UNSUPPORTED;

	into.height = numbers [ 0 ];
	into.width = numbers [ 1 ];
	into.bottom_up = signs [ 0 ] == '+';
	into.pixels_at = at + 1;

	if ( into.width <= 0 || into.height <= 0 )
		return status::BAD_HEADER;

	if ( !size_allowed ( into.width, into.height ) )
		return status::TOO_LARGE;

	return status::OK;

}

void image::hdr_decode ( const uint8_t* rgbe, float* out ) {

	if ( rgbe [ 3 ] == 0 ) {

		out [ 0 ] = 0.0f;
		out [ 1 ] = 0.0f;
		out [ 2 ] = 0.0f;

		return;

	}

	float step = stock::scale_exponent ( 1.0f, static_cast < int32_t > ( rgbe [ 3 ] ) - HDR_EXPONENT_BIAS );

	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] = ( static_cast < float > ( rgbe [ c ] ) + 0.5f ) * step;

}

void image::hdr_encode ( const float* rgb, uint8_t* out ) {

	float largest = stock::max ( stock::max ( rgb [ 0 ], rgb [ 1 ] ), rgb [ 2 ] );

	if ( !( largest > 1e-32f ) ) {

		out [ 0 ] = 0;
		out [ 1 ] = 0;
		out [ 2 ] = 0;
		out [ 3 ] = 0;

		return;

	}

	int32_t exponent = 0;
	float mantissa = stock::split_exponent ( largest, exponent );

	if ( exponent + 128 > 255 ) {

		out [ 0 ] = 255;
		out [ 1 ] = 255;
		out [ 2 ] = 255;
		out [ 3 ] = 255;

		return;

	}

	if ( exponent + 128 < 1 ) {

		out [ 0 ] = 0;
		out [ 1 ] = 0;
		out [ 2 ] = 0;
		out [ 3 ] = 0;

		return;

	}

	float scale = mantissa * 256.0f / largest;

	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] = static_cast < uint8_t > ( stock::clamp ( stock::max ( rgb [ c ], 0.0f ) * scale, 0.0f, 255.0f ) );

	out [ 3 ] = static_cast < uint8_t > ( exponent + 128 );

}

image::status image::hdr_scanline ( const uint8_t* data, int64_t size, int64_t& at, int32_t width, uint8_t* out ) {

	if ( width < HDR_NEW_RUNS_LOWEST || width > HDR_NEW_RUNS_HIGHEST || at + 4 > size || data [ at ] != 2 || data [ at + 1 ] != 2 || ( data [ at + 2 ] & 0x80 ) != 0 )
		return hdr_scanline_old ( data, size, at, width, out );

	if ( ( ( static_cast < int32_t > ( data [ at + 2 ] ) << 8 ) | data [ at + 3 ] ) != width )
		return status::BAD_DATA;

	at += 4;

	for ( int32_t channel = 0; channel < 4; channel++ ) {

		int32_t filled = 0;

		while ( filled < width ) {

			if ( at >= size )
				return status::TRUNCATED;

			int32_t count = data [ at++ ];

			if ( count > 128 ) {

				count -= 128;

				if ( at >= size )
					return status::TRUNCATED;

				if ( count > width - filled )
					return status::BAD_DATA;

				uint8_t value = data [ at++ ];

				for ( int32_t i = 0; i < count; i++ )
					out [ ( filled + i ) * 4 + channel ] = value;

			} else {

				if ( count == 0 || count > width - filled )
					return status::BAD_DATA;

				if ( at + count > size )
					return status::TRUNCATED;

				for ( int32_t i = 0; i < count; i++ )
					out [ ( filled + i ) * 4 + channel ] = data [ at + i ];

				at += count;

			}

			filled += count;

		}

	}

	return status::OK;

}

image::status image::hdr_scanline_old ( const uint8_t* data, int64_t size, int64_t& at, int32_t width, uint8_t* out ) {

	int32_t filled = 0;
	int32_t shift = 0;

	while ( filled < width ) {

		if ( at + 4 > size )
			return status::TRUNCATED;

		const uint8_t* pixel = data + at;

		at += 4;

		if ( pixel [ 0 ] == 1 && pixel [ 1 ] == 1 && pixel [ 2 ] == 1 ) {

			if ( filled == 0 || shift > 24 )
				return status::BAD_DATA;

			int64_t repeat = static_cast < int64_t > ( pixel [ 3 ] ) << shift;

			if ( repeat > width - filled )
				return status::BAD_DATA;

			for ( int64_t i = 0; i < repeat; i++ )
				stock::bytes_copy ( out + ( filled + i ) * 4, out + ( filled - 1 ) * 4, 4 );

			filled += static_cast < int32_t > ( repeat );
			shift += 8;

			continue;

		}

		stock::bytes_copy ( out + filled * 4, pixel, 4 );
		filled++;
		shift = 0;

	}

	return status::OK;

}

image::status image::hdr_read ( const uint8_t* data, int64_t size, picture& into ) {

	into.reset ( );

	hdr_header header;
	status found = hdr_read_header ( data, size, header );

	if ( found != status::OK )
		return found;

	picture work;
	stock::list < uint8_t > line;

	if ( !work.create ( header.width, header.height, layout::RGB32F ) )
		return status::NO_MEMORY;

	work.srgb = false;
	line.resize ( header.width * 4 );

	int64_t at = header.pixels_at;

	for ( int32_t y = 0; y < header.height; y++ ) {

		status read = hdr_scanline ( data, size, at, header.width, line.data ( ) );

		if ( read != status::OK )
			return read;

		int32_t row = header.bottom_up ? header.height - 1 - y : y;
		uint8_t* target = work.pixels + static_cast < int64_t > ( row ) * header.width * 12;

		for ( int32_t x = 0; x < header.width; x++ ) {

			float rgb [ 3 ] = { };

			hdr_decode ( line.data ( ) + x * 4, rgb );
			stock::bytes_copy ( target + x * 12, rgb, 12 );

		}

	}

	into = stock::move ( work );

	return status::OK;

}

void image::hdr_write_channel ( const uint8_t* values, int32_t count, stock::list < uint8_t >& into ) {

	int32_t at = 0;

	while ( at < count ) {

		int32_t run = 1;

		while ( at + run < count && run < HDR_RUN_MOST && values [ ( at + run ) * 4 ] == values [ at * 4 ] )
			run++;

		if ( run >= HDR_RUN_SHORTEST ) {

			into.push ( static_cast < uint8_t > ( 128 + run ) );
			into.push ( values [ at * 4 ] );
			at += run;

			continue;

		}

		int32_t literal = 0;

		while ( at + literal < count && literal < HDR_LITERAL_MOST ) {

			int32_t ahead = 1;

			while ( at + literal + ahead < count && ahead < HDR_RUN_SHORTEST && values [ ( at + literal + ahead ) * 4 ] == values [ ( at + literal ) * 4 ] )
				ahead++;

			if ( ahead >= HDR_RUN_SHORTEST )
				break;

			literal++;

		}

		if ( literal == 0 )
			literal = 1;

		into.push ( static_cast < uint8_t > ( literal ) );

		for ( int32_t i = 0; i < literal; i++ )
			into.push ( values [ ( at + i ) * 4 ] );

		at += literal;

	}

}

bool image::hdr_write ( const picture& from, stock::list < uint8_t >& into ) {

	into.clear ( );

	if ( !from.pixels || from.width <= 0 || from.height <= 0 || ( from.form != layout::RGB32F && from.form != layout::RGBA32F ) )
		return false;

	stock::writer head;
	int32_t step = from.form == layout::RGBA32F ? 16 : 12;
	stock::list < uint8_t > line;

	head.add ( hdr_signature ).add ( "\nFORMAT=32-bit_rle_rgbe\n\n-Y " ).number ( from.height ).add ( " +X " ).number ( from.width ).letter ( '\n' );
	into.add ( reinterpret_cast < const uint8_t* > ( head.get ( ) ), head.size ( ) );
	line.resize ( from.width * 4 );

	bool packed = from.width >= HDR_NEW_RUNS_LOWEST && from.width <= HDR_NEW_RUNS_HIGHEST;

	for ( int32_t y = 0; y < from.height; y++ ) {

		const uint8_t* source = from.pixels + static_cast < int64_t > ( y ) * from.width * step;

		for ( int32_t x = 0; x < from.width; x++ ) {

			float rgb [ 3 ] = { };

			stock::bytes_copy ( rgb, source + x * step, 12 );
			hdr_encode ( rgb, line.data ( ) + x * 4 );

		}

		if ( !packed ) {

			for ( int32_t x = 0; x < from.width; x++ )
				if ( line [ x * 4 ] == 1 && line [ x * 4 + 1 ] == 1 && line [ x * 4 + 2 ] == 1 )
					line [ x * 4 + 2 ] = 2;

			into.add ( line.data ( ), line.count ( ) );

			continue;

		}

		into.push ( 2 );
		into.push ( 2 );
		into.push ( static_cast < uint8_t > ( from.width >> 8 ) );
		into.push ( static_cast < uint8_t > ( from.width & 0xFF ) );

		for ( int32_t channel = 0; channel < 4; channel++ )
			hdr_write_channel ( line.data ( ) + channel, from.width, into );

	}

	return true;

}