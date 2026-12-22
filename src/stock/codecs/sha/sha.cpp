#include "stock/codecs/sha/sha.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/endian/endian.h"
#include "stock/essentials/basics/basics.h"

constinit const stock::sha_numbers stock::sha_table = stock::sha_numbers_make ( );

void stock::sha1::add ( const void* data, int64_t size ) {

	const uint8_t* at = static_cast < const uint8_t* > ( data );

	total += static_cast < uint64_t > ( size );

	if ( held > 0 ) {

		int32_t fits = static_cast < int32_t > ( min ( static_cast < int64_t > ( 64 - held ), size ) );

		bytes_copy ( block + held, at, fits );
		held += fits;
		at += fits;
		size -= fits;

		if ( held < 64 )
			return;

		step ( block );
		held = 0;

	}

	while ( size >= 64 ) {

		step ( at );
		at += 64;
		size -= 64;

	}

	bytes_copy ( block, at, size );
	held = static_cast < int32_t > ( size );

}

void stock::sha1::finish ( uint8_t* out ) {

	block [ held++ ] = 0x80;

	if ( held > 56 ) {

		bytes_zero ( block + held, 64 - held );
		step ( block );
		held = 0;

	}

	bytes_zero ( block + held, 56 - held );
	write_be64 ( block + 56, total * 8 );
	step ( block );

	for ( int32_t i = 0; i < 5; i++ )
		write_be32 ( out + i * 4, state [ i ] );

}

void stock::sha1::step ( const uint8_t* from ) {

	uint32_t words [ 80 ];
	uint32_t a = state [ 0 ];
	uint32_t b = state [ 1 ];
	uint32_t c = state [ 2 ];
	uint32_t d = state [ 3 ];
	uint32_t e = state [ 4 ];

	for ( int32_t i = 0; i < 16; i++ )
		words [ i ] = read_be32 ( from + i * 4 );

	for ( int32_t i = 16; i < 80; i++ )
		words [ i ] = sha_turn_32 ( words [ i - 3 ] ^ words [ i - 8 ] ^ words [ i - 14 ] ^ words [ i - 16 ], 31 );

	for ( int32_t i = 0; i < 80; i++ ) {

		uint32_t mixed = i < 20 ? ( ( b & c ) | ( ~b & d ) ) : i < 40 ? ( b ^ c ^ d ) : i < 60 ? ( ( b & c ) | ( b & d ) | ( c & d ) ) : ( b ^ c ^ d );
		uint32_t added = i < 20 ? SHA1_ROUND_ONE : i < 40 ? SHA1_ROUND_TWO : i < 60 ? SHA1_ROUND_THREE : SHA1_ROUND_FOUR;
		uint32_t next = sha_turn_32 ( a, 27 ) + mixed + e + added + words [ i ];

		e = d;
		d = c;
		c = sha_turn_32 ( b, 2 );
		b = a;
		a = next;

	}

	state [ 0 ] += a;
	state [ 1 ] += b;
	state [ 2 ] += c;
	state [ 3 ] += d;
	state [ 4 ] += e;

}

stock::sha256::sha256 ( ) {

	for ( int32_t i = 0; i < 8; i++ )
		state [ i ] = static_cast < uint32_t > ( sha_table.start [ i ] >> 32 );

}

void stock::sha256::add ( const void* data, int64_t size ) {

	const uint8_t* at = static_cast < const uint8_t* > ( data );

	total += static_cast < uint64_t > ( size );

	if ( held > 0 ) {

		int32_t fits = static_cast < int32_t > ( min ( static_cast < int64_t > ( 64 - held ), size ) );

		bytes_copy ( block + held, at, fits );
		held += fits;
		at += fits;
		size -= fits;

		if ( held < 64 )
			return;

		step ( block );
		held = 0;

	}

	while ( size >= 64 ) {

		step ( at );
		at += 64;
		size -= 64;

	}

	bytes_copy ( block, at, size );
	held = static_cast < int32_t > ( size );

}

void stock::sha256::finish ( uint8_t* out ) {

	block [ held++ ] = 0x80;

	if ( held > 56 ) {

		bytes_zero ( block + held, 64 - held );
		step ( block );
		held = 0;

	}

	bytes_zero ( block + held, 56 - held );
	write_be64 ( block + 56, total * 8 );
	step ( block );

	for ( int32_t i = 0; i < 8; i++ )
		write_be32 ( out + i * 4, state [ i ] );

}

void stock::sha256::step ( const uint8_t* from ) {

	uint32_t words [ 64 ];
	uint32_t a = state [ 0 ];
	uint32_t b = state [ 1 ];
	uint32_t c = state [ 2 ];
	uint32_t d = state [ 3 ];
	uint32_t e = state [ 4 ];
	uint32_t f = state [ 5 ];
	uint32_t g = state [ 6 ];
	uint32_t h = state [ 7 ];

	for ( int32_t i = 0; i < 16; i++ )
		words [ i ] = read_be32 ( from + i * 4 );

	for ( int32_t i = 16; i < 64; i++ ) {

		uint32_t early = words [ i - 15 ];
		uint32_t late = words [ i - 2 ];

		words [ i ] = words [ i - 16 ] + ( sha_turn_32 ( early, 7 ) ^ sha_turn_32 ( early, 18 ) ^ ( early >> 3 ) ) + words [ i - 7 ] + ( sha_turn_32 ( late, 17 ) ^ sha_turn_32 ( late, 19 ) ^ ( late >> 10 ) );

	}

	for ( int32_t i = 0; i < 64; i++ ) {

		uint32_t one = h + ( sha_turn_32 ( e, 6 ) ^ sha_turn_32 ( e, 11 ) ^ sha_turn_32 ( e, 25 ) ) + ( ( e & f ) ^ ( ~e & g ) ) + static_cast < uint32_t > ( sha_table.rounds [ i ] >> 32 ) + words [ i ];
		uint32_t two = ( sha_turn_32 ( a, 2 ) ^ sha_turn_32 ( a, 13 ) ^ sha_turn_32 ( a, 22 ) ) + ( ( a & b ) ^ ( a & c ) ^ ( b & c ) );

		h = g;
		g = f;
		f = e;
		e = d + one;
		d = c;
		c = b;
		b = a;
		a = one + two;

	}

	state [ 0 ] += a;
	state [ 1 ] += b;
	state [ 2 ] += c;
	state [ 3 ] += d;
	state [ 4 ] += e;
	state [ 5 ] += f;
	state [ 6 ] += g;
	state [ 7 ] += h;

}

stock::sha512::sha512 ( ) {

	for ( int32_t i = 0; i < 8; i++ )
		state [ i ] = sha_table.start [ i ];

}

void stock::sha512::add ( const void* data, int64_t size ) {

	const uint8_t* at = static_cast < const uint8_t* > ( data );

	total += static_cast < uint64_t > ( size );

	if ( held > 0 ) {

		int32_t fits = static_cast < int32_t > ( min ( static_cast < int64_t > ( 128 - held ), size ) );

		bytes_copy ( block + held, at, fits );
		held += fits;
		at += fits;
		size -= fits;

		if ( held < 128 )
			return;

		step ( block );
		held = 0;

	}

	while ( size >= 128 ) {

		step ( at );
		at += 128;
		size -= 128;

	}

	bytes_copy ( block, at, size );
	held = static_cast < int32_t > ( size );

}

void stock::sha512::finish ( uint8_t* out ) {

	block [ held++ ] = 0x80;

	if ( held > 112 ) {

		bytes_zero ( block + held, 128 - held );
		step ( block );
		held = 0;

	}

	bytes_zero ( block + held, 112 - held );
	write_be64 ( block + 112, total >> 61 );
	write_be64 ( block + 120, total << 3 );
	step ( block );

	for ( int32_t i = 0; i < 8; i++ )
		write_be64 ( out + i * 8, state [ i ] );

}

void stock::sha512::step ( const uint8_t* from ) {

	uint64_t words [ 80 ];
	uint64_t a = state [ 0 ];
	uint64_t b = state [ 1 ];
	uint64_t c = state [ 2 ];
	uint64_t d = state [ 3 ];
	uint64_t e = state [ 4 ];
	uint64_t f = state [ 5 ];
	uint64_t g = state [ 6 ];
	uint64_t h = state [ 7 ];

	for ( int32_t i = 0; i < 16; i++ )
		words [ i ] = read_be64 ( from + i * 8 );

	for ( int32_t i = 16; i < 80; i++ ) {

		uint64_t early = words [ i - 15 ];
		uint64_t late = words [ i - 2 ];

		words [ i ] = words [ i - 16 ] + ( sha_turn_64 ( early, 1 ) ^ sha_turn_64 ( early, 8 ) ^ ( early >> 7 ) ) + words [ i - 7 ] + ( sha_turn_64 ( late, 19 ) ^ sha_turn_64 ( late, 61 ) ^ ( late >> 6 ) );

	}

	for ( int32_t i = 0; i < 80; i++ ) {

		uint64_t one = h + ( sha_turn_64 ( e, 14 ) ^ sha_turn_64 ( e, 18 ) ^ sha_turn_64 ( e, 41 ) ) + ( ( e & f ) ^ ( ~e & g ) ) + sha_table.rounds [ i ] + words [ i ];
		uint64_t two = ( sha_turn_64 ( a, 28 ) ^ sha_turn_64 ( a, 34 ) ^ sha_turn_64 ( a, 39 ) ) + ( ( a & b ) ^ ( a & c ) ^ ( b & c ) );

		h = g;
		g = f;
		f = e;
		e = d + one;
		d = c;
		c = b;
		b = a;
		a = one + two;

	}

	state [ 0 ] += a;
	state [ 1 ] += b;
	state [ 2 ] += c;
	state [ 3 ] += d;
	state [ 4 ] += e;
	state [ 5 ] += f;
	state [ 6 ] += g;
	state [ 7 ] += h;

}

void stock::sha1_of ( const void* data, int64_t size, uint8_t* out ) {

	sha1 hash;

	hash.add ( data, size );
	hash.finish ( out );

}

void stock::sha256_of ( const void* data, int64_t size, uint8_t* out ) {

	sha256 hash;

	hash.add ( data, size );
	hash.finish ( out );

}

void stock::sha384_of ( const void* data, int64_t size, uint8_t* out ) {

	sha512 hash;
	uint8_t whole [ SHA512_SIZE ] = { };

	for ( int32_t i = 0; i < 8; i++ )
		hash.state [ i ] = sha_table.start_384 [ i ];

	hash.add ( data, size );
	hash.finish ( whole );
	bytes_copy ( out, whole, SHA384_SIZE );

}

void stock::sha512_of ( const void* data, int64_t size, uint8_t* out ) {

	sha512 hash;

	hash.add ( data, size );
	hash.finish ( out );

}