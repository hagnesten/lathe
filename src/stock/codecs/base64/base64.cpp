#include "stock/codecs/base64/base64.h"

bool stock::base64_url ( base64_form form ) {

	return form == base64_form::URL || form == base64_form::URL_BARE;

}

bool stock::base64_padded ( base64_form form ) {

	return form == base64_form::STANDARD || form == base64_form::URL;

}

int32_t stock::base64_value ( char letter, bool url ) {

	if ( letter >= 'A' && letter <= 'Z' )
		return letter - 'A';

	if ( letter >= 'a' && letter <= 'z' )
		return letter - 'a' + 26;

	if ( letter >= '0' && letter <= '9' )
		return letter - '0' + 52;

	if ( letter == ( url ? '-' : '+' ) )
		return 62;

	if ( letter == ( url ? '_' : '/' ) )
		return 63;

	return -1;

}

stock::text stock::base64_write ( const void* data, int64_t size, base64_form form ) {

	LATHE_CHECK ( size >= 0 && size <= 1500000000 );

	const char* marks = base64_url ( form ) ? "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_" : "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	const uint8_t* at = static_cast < const uint8_t* > ( data );
	list < char > made;

	made.reserve ( static_cast < int32_t > ( ( size + 2 ) / 3 * 4 ) );

	for ( ; size >= 3; size -= 3, at += 3 ) {

		uint32_t group = ( static_cast < uint32_t > ( at [ 0 ] ) << 16 ) | ( static_cast < uint32_t > ( at [ 1 ] ) << 8 ) | at [ 2 ];

		made.push ( marks [ group >> 18 ] );
		made.push ( marks [ ( group >> 12 ) & 63 ] );
		made.push ( marks [ ( group >> 6 ) & 63 ] );
		made.push ( marks [ group & 63 ] );

	}

	if ( size > 0 ) {

		uint32_t group = ( static_cast < uint32_t > ( at [ 0 ] ) << 16 ) | ( size == 2 ? static_cast < uint32_t > ( at [ 1 ] ) << 8 : 0 );

		made.push ( marks [ group >> 18 ] );
		made.push ( marks [ ( group >> 12 ) & 63 ] );

		if ( size == 2 )
			made.push ( marks [ ( group >> 6 ) & 63 ] );

		for ( int64_t i = size; i < 3 && base64_padded ( form ); i++ )
			made.push ( '=' );

	}

	return text ( made.data ( ), made.count ( ) );

}

bool stock::base64_read ( const char* letters, int32_t amount, list < uint8_t >& out, base64_form form ) {

	bool url = base64_url ( form );
	int32_t body = amount;

	out.clear ( );

	if ( base64_padded ( form ) ) {

		if ( amount % 4 != 0 )
			return false;

		while ( body > 0 && amount - body < 2 && letters [ body - 1 ] == '=' )
			body--;

	}

	if ( body % 4 == 1 )
		return false;

	out.reserve ( body / 4 * 3 + 2 );

	for ( int32_t at = 0; at < body; at += 4 ) {

		int32_t count = min ( body - at, 4 );
		uint32_t group = 0;

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t value = base64_value ( letters [ at + i ], url );

			if ( value < 0 ) {

				out.clear ( );

				return false;

			}

			group |= static_cast < uint32_t > ( value ) << ( 18 - i * 6 );

		}

		if ( ( count == 2 && ( group & 0xFFFF ) != 0 ) || ( count == 3 && ( group & 0xFF ) != 0 ) ) {

			out.clear ( );

			return false;

		}

		out.push ( static_cast < uint8_t > ( group >> 16 ) );

		if ( count >= 3 )
			out.push ( static_cast < uint8_t > ( group >> 8 ) );

		if ( count == 4 )
			out.push ( static_cast < uint8_t > ( group ) );

	}

	return true;

}