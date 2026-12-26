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

bool stock::utf8_from_wide ( const char* letters, int32_t amount, list < char >& out ) {

	uint8_t first = amount >= 2 ? static_cast < uint8_t > ( letters [ 0 ] ) : 0;
	uint8_t second = amount >= 2 ? static_cast < uint8_t > ( letters [ 1 ] ) : 0;
	bool little = first == 0xFF && second == 0xFE;

	out.clear ( );

	if ( !little && !( first == 0xFE && second == 0xFF ) )
		return false;

	uint32_t high = 0;

	for ( int32_t at = 2; at + 1 < amount; at += 2 ) {

		uint32_t code = static_cast < uint32_t > ( static_cast < uint8_t > ( letters [ little ? at + 1 : at ] ) ) << 8 | static_cast < uint8_t > ( letters [ little ? at : at + 1 ] );
		char bytes [ 4 ];

		if ( code >= 0xD800 && code <= 0xDBFF ) {

			high = code;

			continue;

		}

		if ( high && code >= 0xDC00 && code <= 0xDFFF )
			code = 0x10000 + ( ( high - 0xD800 ) << 10 ) + ( code - 0xDC00 );

		high = 0;
		out.add ( bytes, utf8_write ( code, bytes ) );

	}

	return true;

}

uint32_t stock::utf8_western ( uint8_t letter ) {

	const uint16_t signs [ 32 ] = { 0x20AC, 0x81, 0x201A, 0x192, 0x201E, 0x2026, 0x2020, 0x2021, 0x2C6, 0x2030, 0x160, 0x2039, 0x152, 0x8D, 0x17D, 0x8F, 0x90, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x2DC, 0x2122, 0x161, 0x203A, 0x153, 0x9D, 0x17E, 0x178 };

	return letter >= 0x80 && letter < 0xA0 ? signs [ letter - 0x80 ] : letter;

}

void stock::utf8_from_western ( const char* letters, int32_t amount, list < char >& out ) {

	out.clear ( );
	out.reserve ( amount );

	for ( int32_t at = 0; at < amount; at++ ) {

		char bytes [ 4 ];

		out.add ( bytes, utf8_write ( utf8_western ( static_cast < uint8_t > ( letters [ at ] ) ), bytes ) );

	}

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