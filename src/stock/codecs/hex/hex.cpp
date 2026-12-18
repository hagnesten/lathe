#include "stock/codecs/hex/hex.h"

int32_t stock::hex_value ( char letter ) {

	if ( letter >= '0' && letter <= '9' )
		return letter - '0';

	if ( letter >= 'a' && letter <= 'f' )
		return letter - 'a' + 10;

	if ( letter >= 'A' && letter <= 'F' )
		return letter - 'A' + 10;

	return -1;

}

stock::text stock::hex_write ( const void* data, int64_t size, bool capitals ) {

	LATHE_CHECK ( size >= 0 && size <= 1000000000 );

	const char* marks = capitals ? "0123456789ABCDEF" : "0123456789abcdef";
	const uint8_t* at = static_cast < const uint8_t* > ( data );
	list < char > made;

	made.reserve ( static_cast < int32_t > ( size * 2 ) );

	for ( int64_t i = 0; i < size; i++ ) {

		made.push ( marks [ at [ i ] >> 4 ] );
		made.push ( marks [ at [ i ] & 15 ] );

	}

	return text ( made.data ( ), made.count ( ) );

}

bool stock::hex_read ( const char* letters, int32_t amount, list < uint8_t >& out ) {

	out.clear ( );

	if ( amount % 2 != 0 )
		return false;

	out.reserve ( amount / 2 );

	for ( int32_t at = 0; at < amount; at += 2 ) {

		int32_t high = hex_value ( letters [ at ] );
		int32_t low = hex_value ( letters [ at + 1 ] );

		if ( high < 0 || low < 0 ) {

			out.clear ( );

			return false;

		}

		out.push ( static_cast < uint8_t > ( high * 16 + low ) );

	}

	return true;

}