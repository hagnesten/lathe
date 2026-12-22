#include "image/palette/palette.h"
#include "image/convert/convert.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

bool image::palette_gather ( const picture& from, stock::list < uint32_t >& out ) {

	picture plain;

	out.clear ( );

	if ( from.empty ( ) || !convert ( from, layout::RGBA8, plain ) )
		return false;

	int64_t pixels = static_cast < int64_t > ( plain.width ) * plain.height;

	for ( int64_t i = 0; i < pixels; i++ ) {

		const uint8_t* at = plain.pixels + i * 4;

		if ( at [ 3 ] < PALETTE_OPAQUE )
			continue;

		uint32_t color = static_cast < uint32_t > ( at [ 0 ] ) << 16 | static_cast < uint32_t > ( at [ 1 ] ) << 8 | at [ 2 ];
		bool known = false;

		for ( uint32_t one : out )
			known = known || one == color;

		if ( known )
			continue;

		if ( out.count ( ) >= PALETTE_COLORS_MOST )
			return false;

		out.push ( color );

	}

	return !out.empty ( );

}

bool image::palette_parse ( const char* letters, stock::list < uint32_t >& out ) {

	out.clear ( );

	if ( !letters )
		return false;

	int32_t at = 0;

	while ( letters [ at ] ) {

		char one = letters [ at ];

		if ( one == ' ' || one == ',' || one == '\t' || one == '#' ) {

			at++;

			continue;

		}

		uint32_t color = 0;

		for ( int32_t digit = 0; digit < 6; digit++ ) {

			int32_t value = stock::scan_hex_digit ( letters [ at + digit ] );

			if ( value < 0 )
				return false;

			color = color << 4 | static_cast < uint32_t > ( value );

		}

		at += 6;

		if ( letters [ at ] && letters [ at ] != ' ' && letters [ at ] != ',' && letters [ at ] != '\t' )
			return false;

		if ( out.count ( ) >= PALETTE_COLORS_MOST )
			return false;

		out.push ( color );

	}

	return !out.empty ( );

}

stock::text image::palette_text ( const stock::list < uint32_t >& colors ) {

	stock::writer out;

	for ( int32_t i = 0; i < colors.count ( ); i++ ) {

		if ( i > 0 )
			out.letter ( ' ' );

		out.letter ( '#' ).hex ( colors [ i ], 6 );

	}

	return stock::text ( out.get ( ) );

}

int32_t image::palette_nearest ( const stock::list < uint32_t >& colors, int32_t red, int32_t green, int32_t blue ) {

	int32_t best = -1;
	int64_t closest = 0;

	for ( int32_t i = 0; i < colors.count ( ); i++ ) {

		int64_t dr = static_cast < int64_t > ( ( colors [ i ] >> 16 ) & 0xFFu ) - red;
		int64_t dg = static_cast < int64_t > ( ( colors [ i ] >> 8 ) & 0xFFu ) - green;
		int64_t db = static_cast < int64_t > ( colors [ i ] & 0xFFu ) - blue;
		int64_t far = dr * dr * PALETTE_RED_WEIGHT + dg * dg * PALETTE_GREEN_WEIGHT + db * db * PALETTE_BLUE_WEIGHT;

		if ( best < 0 || far < closest ) {

			best = i;
			closest = far;

		}

	}

	return best;

}

void image::palette_apply ( const stock::list < uint32_t >& colors, uint8_t* rgba, int64_t pixels ) {

	if ( colors.empty ( ) )
		return;

	for ( int64_t i = 0; i < pixels; i++ ) {

		uint8_t* at = rgba + i * 4;

		if ( at [ 3 ] == 0 )
			continue;

		uint32_t color = colors [ palette_nearest ( colors, at [ 0 ], at [ 1 ], at [ 2 ] ) ];

		at [ 0 ] = static_cast < uint8_t > ( color >> 16 );
		at [ 1 ] = static_cast < uint8_t > ( color >> 8 );
		at [ 2 ] = static_cast < uint8_t > ( color );

	}

}

bool image::palette_holds ( const stock::list < uint32_t >& colors, const uint8_t* rgba, int64_t pixels ) {

	for ( int64_t i = 0; i < pixels; i++ ) {

		const uint8_t* at = rgba + i * 4;
		uint32_t color = static_cast < uint32_t > ( at [ 0 ] ) << 16 | static_cast < uint32_t > ( at [ 1 ] ) << 8 | at [ 2 ];
		bool found = at [ 3 ] == 0;

		for ( int32_t c = 0; !found && c < colors.count ( ); c++ )
			found = colors [ c ] == color;

		if ( !found )
			return false;

	}

	return true;

}