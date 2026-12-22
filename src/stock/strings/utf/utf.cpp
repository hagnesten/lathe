#include "stock/strings/utf/utf.h"

int32_t stock::utf8_read ( const char* letters, int32_t left, uint32_t& code ) {

	code = UTF_REPLACEMENT;

	if ( left <= 0 )
		return 0;

	uint8_t first = static_cast < uint8_t > ( letters [ 0 ] );

	if ( first < 0x80 ) {

		code = first;

		return 1;

	}

	int32_t more = first >= 0xF0 ? 3 : first >= 0xE0 ? 2 : first >= 0xC2 ? 1 : 0;

	if ( more == 0 || first > 0xF4 || more >= left )
		return 1;

	uint32_t made = first & ( 0x3Fu >> more );

	for ( int32_t i = 1; i <= more; i++ ) {

		uint8_t next = static_cast < uint8_t > ( letters [ i ] );

		if ( ( next & 0xC0 ) != 0x80 )
			return 1;

		made = ( made << 6 ) | ( next & 0x3Fu );

	}

	if ( ( more == 2 && made < 0x800 ) || ( more == 3 && made < 0x10000 ) || made > 0x10FFFF || ( made >= 0xD800 && made <= 0xDFFF ) )
		return 1;

	code = made;

	return more + 1;

}

int32_t stock::utf8_write ( uint32_t code, char* out ) {

	if ( code > 0x10FFFF || ( code >= 0xD800 && code <= 0xDFFF ) )
		code = UTF_REPLACEMENT;

	if ( code < 0x80 ) {

		out [ 0 ] = static_cast < char > ( code );

		return 1;

	}

	if ( code < 0x800 ) {

		out [ 0 ] = static_cast < char > ( 0xC0 | ( code >> 6 ) );
		out [ 1 ] = static_cast < char > ( 0x80 | ( code & 0x3F ) );

		return 2;

	}

	if ( code < 0x10000 ) {

		out [ 0 ] = static_cast < char > ( 0xE0 | ( code >> 12 ) );
		out [ 1 ] = static_cast < char > ( 0x80 | ( ( code >> 6 ) & 0x3F ) );
		out [ 2 ] = static_cast < char > ( 0x80 | ( code & 0x3F ) );

		return 3;

	}

	out [ 0 ] = static_cast < char > ( 0xF0 | ( code >> 18 ) );
	out [ 1 ] = static_cast < char > ( 0x80 | ( ( code >> 12 ) & 0x3F ) );
	out [ 2 ] = static_cast < char > ( 0x80 | ( ( code >> 6 ) & 0x3F ) );
	out [ 3 ] = static_cast < char > ( 0x80 | ( code & 0x3F ) );

	return 4;

}

int32_t stock::utf8_count ( const char* letters, int32_t amount ) {

	int32_t count = 0;

	for ( int32_t at = 0; at < amount; count++ ) {

		uint32_t code = 0;

		at += utf8_read ( letters + at, amount - at, code );

	}

	return count;

}

bool stock::utf8_valid ( const char* letters, int32_t amount ) {

	for ( int32_t at = 0; at < amount; ) {

		uint32_t code = 0;
		int32_t taken = utf8_read ( letters + at, amount - at, code );

		if ( code == UTF_REPLACEMENT && !( taken == 3 && static_cast < uint8_t > ( letters [ at ] ) == 0xEF && static_cast < uint8_t > ( letters [ at + 1 ] ) == 0xBF && static_cast < uint8_t > ( letters [ at + 2 ] ) == 0xBD ) )
			return false;

		at += taken;

	}

	return true;

}

stock::text stock::utf8_mended ( const char* letters, int32_t amount ) {

	list < char > made;

	made.reserve ( amount );

	for ( int32_t at = 0; at < amount; ) {

		uint32_t code = 0;
		char bytes [ 4 ];

		at += utf8_read ( letters + at, amount - at, code );
		made.add ( bytes, utf8_write ( code, bytes ) );

	}

	return text ( made.data ( ), made.count ( ) );

}

void stock::widen ( const char* letters, int32_t amount, list < wchar_t >& out ) {

	out.clear ( );
	out.reserve ( amount + 1 );

	for ( int32_t at = 0; at < amount; ) {

		uint32_t code = 0;

		at += utf8_read ( letters + at, amount - at, code );

		if ( code >= 0x10000 ) {

			out.push ( static_cast < wchar_t > ( 0xD800 + ( ( code - 0x10000 ) >> 10 ) ) );
			out.push ( static_cast < wchar_t > ( 0xDC00 + ( ( code - 0x10000 ) & 0x3FF ) ) );

		} else {

			out.push ( static_cast < wchar_t > ( code ) );

		}

	}

	out.push ( 0 );
	out.pop ( );

}

stock::text stock::narrow ( const wchar_t* letters, int32_t amount ) {

	list < char > made;

	made.reserve ( amount * 3 + 1 );

	for ( int32_t at = 0; at < amount; at++ ) {

		uint32_t code = static_cast < uint16_t > ( letters [ at ] );
		char bytes [ 4 ];

		if ( code >= 0xD800 && code <= 0xDBFF && at + 1 < amount && static_cast < uint16_t > ( letters [ at + 1 ] ) >= 0xDC00 && static_cast < uint16_t > ( letters [ at + 1 ] ) <= 0xDFFF ) {

			code = 0x10000 + ( ( code - 0xD800 ) << 10 ) + ( static_cast < uint16_t > ( letters [ at + 1 ] ) - 0xDC00 );
			at++;

		}

		made.add ( bytes, utf8_write ( code, bytes ) );

	}

	return text ( made.data ( ), made.count ( ) );

}

int32_t stock::wide_length ( const wchar_t* letters ) {

	int32_t count = 0;

	while ( letters && letters [ count ] )
		count++;

	return count;

}