#include "stock/codecs/hex/hex.h"
#include "stock/numbers/parsing/parsing.h"

stock::text stock::hex_write ( const void* data, int64_t size, bool capitals ) {

	LATHE_CHECK ( size >= 0 && size <= 1000000000 );

	const char* marks = capitals ? "0123456789ABCDEF" : "0123456789abcdef";
	const uint8_t* at = static_cast < const uint8_t* > ( data );
	list < char > made;

	made.resize ( static_cast < int32_t > ( size * 2 ) );

	char* into = made.data ( );

	for ( int64_t i = 0; i < size; i++ ) {

		into [ i * 2 ] = marks [ at [ i ] >> 4 ];
		into [ i * 2 + 1 ] = marks [ at [ i ] & 15 ];

	}

	return text ( made.data ( ), made.count ( ) );

}

bool stock::hex_read ( const char* letters, int32_t amount, list < uint8_t >& out ) {

	out.clear ( );

	if ( amount % 2 != 0 )
		return false;

	out.resize ( amount / 2 );

	uint8_t* into = out.data ( );

	for ( int32_t at = 0; at < amount; at += 2 ) {

		int32_t high = scan_hex_digit ( letters [ at ] );
		int32_t low = scan_hex_digit ( letters [ at + 1 ] );

		if ( high < 0 || low < 0 ) {

			out.clear ( );

			return false;

		}

		into [ at / 2 ] = static_cast < uint8_t > ( high * 16 + low );

	}

	return true;

}