#include "stock/memory/bytes/bytes.h"

__attribute__ ( ( no_builtin ) ) void* memcpy ( void* to, const void* from, size_t size ) {

	uint8_t* out = static_cast < uint8_t* > ( to );
	const uint8_t* in = static_cast < const uint8_t* > ( from );

	while ( size >= 8 ) {

		*reinterpret_cast < stock::loose_word* > ( out ) = *reinterpret_cast < const stock::loose_word* > ( in );
		out += 8;
		in += 8;
		size -= 8;

	}

	while ( size > 0 ) {

		*out++ = *in++;
		size--;

	}

	return to;

}

__attribute__ ( ( no_builtin ) ) void* memmove ( void* to, const void* from, size_t size ) {

	uint8_t* out = static_cast < uint8_t* > ( to );
	const uint8_t* in = static_cast < const uint8_t* > ( from );

	if ( out <= in || out >= in + size )
		return memcpy ( to, from, size );

	out += size;
	in += size;

	while ( size >= 8 ) {

		out -= 8;
		in -= 8;
		size -= 8;
		*reinterpret_cast < stock::loose_word* > ( out ) = *reinterpret_cast < const stock::loose_word* > ( in );

	}

	while ( size > 0 ) {

		*--out = *--in;
		size--;

	}

	return to;

}

__attribute__ ( ( no_builtin ) ) void* memset ( void* to, int value, size_t size ) {

	uint8_t* out = static_cast < uint8_t* > ( to );
	uint64_t wide = static_cast < uint8_t > ( value ) * 0x0101010101010101ull;

	while ( size >= 8 ) {

		*reinterpret_cast < stock::loose_word* > ( out ) = wide;
		out += 8;
		size -= 8;

	}

	while ( size > 0 ) {

		*out++ = static_cast < uint8_t > ( value );
		size--;

	}

	return to;

}

__attribute__ ( ( no_builtin ) ) int memcmp ( const void* a, const void* b, size_t size ) {

	const uint8_t* one = static_cast < const uint8_t* > ( a );
	const uint8_t* two = static_cast < const uint8_t* > ( b );

	while ( size >= 8 && *reinterpret_cast < const stock::loose_word* > ( one ) == *reinterpret_cast < const stock::loose_word* > ( two ) ) {

		one += 8;
		two += 8;
		size -= 8;

	}

	while ( size > 0 ) {

		if ( *one != *two )
			return *one < *two ? -1 : 1;

		one++;
		two++;
		size--;

	}

	return 0;

}