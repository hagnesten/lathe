#include "stock/codecs/adler/adler.h"

uint32_t stock::adler32 ( const void* data, int64_t size, uint32_t before ) {

	const uint8_t* at = static_cast < const uint8_t* > ( data );
	uint32_t low = before & 0xFFFF;
	uint32_t high = before >> 16;

	while ( size > 0 ) {

		int32_t run = size > ADLER_RUN_MOST ? ADLER_RUN_MOST : static_cast < int32_t > ( size );

		size -= run;

		while ( run >= 8 ) {

			low += at [ 0 ];
			high += low;
			low += at [ 1 ];
			high += low;
			low += at [ 2 ];
			high += low;
			low += at [ 3 ];
			high += low;
			low += at [ 4 ];
			high += low;
			low += at [ 5 ];
			high += low;
			low += at [ 6 ];
			high += low;
			low += at [ 7 ];
			high += low;
			at += 8;
			run -= 8;

		}

		while ( run > 0 ) {

			low += *at++;
			high += low;
			run--;

		}

		low %= ADLER_MODULUS;
		high %= ADLER_MODULUS;

	}

	return ( high << 16 ) | low;

}