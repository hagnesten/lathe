#include "stock/ciphers/poly1305/poly1305.h"
#include "stock/essentials/bits/bits.h"
#include "stock/essentials/endian/endian.h"

void stock::poly1305::start ( const uint8_t* key ) {

	uint64_t low = read_le64 ( key ) & 0x0FFFFFFC0FFFFFFFull;
	uint64_t high = read_le64 ( key + 8 ) & 0x0FFFFFFC0FFFFFFCull;

	*this = poly1305 ( );
	factor [ 0 ] = low & POLY1305_LOW_MASK;
	factor [ 1 ] = ( ( low >> 44 ) | ( high << 20 ) ) & POLY1305_LOW_MASK;
	factor [ 2 ] = high >> 24;
	pad [ 0 ] = read_le64 ( key + 16 );
	pad [ 1 ] = read_le64 ( key + 24 );

}

void stock::poly1305::step ( const uint8_t* block, uint64_t top ) {

	uint64_t low = read_le64 ( block );
	uint64_t high = read_le64 ( block + 8 );
	uint64_t a = sum [ 0 ] + ( low & POLY1305_LOW_MASK );
	uint64_t b = sum [ 1 ] + ( ( ( low >> 44 ) | ( high << 20 ) ) & POLY1305_LOW_MASK );
	uint64_t c = sum [ 2 ] + ( high >> 24 ) + ( top << 40 );
	uint64_t folded_one = factor [ 1 ] * 20;
	uint64_t folded_two = factor [ 2 ] * 20;
	uint128_t first = static_cast < uint128_t > ( a ) * factor [ 0 ] + static_cast < uint128_t > ( b ) * folded_two + static_cast < uint128_t > ( c ) * folded_one;
	uint128_t second = static_cast < uint128_t > ( a ) * factor [ 1 ] + static_cast < uint128_t > ( b ) * factor [ 0 ] + static_cast < uint128_t > ( c ) * folded_two;
	uint128_t third = static_cast < uint128_t > ( a ) * factor [ 2 ] + static_cast < uint128_t > ( b ) * factor [ 1 ] + static_cast < uint128_t > ( c ) * factor [ 0 ];

	second += static_cast < uint64_t > ( first >> 44 );
	third += static_cast < uint64_t > ( second >> 44 );
	sum [ 0 ] = ( static_cast < uint64_t > ( first ) & POLY1305_LOW_MASK ) + static_cast < uint64_t > ( third >> 42 ) * 5;
	sum [ 1 ] = ( static_cast < uint64_t > ( second ) & POLY1305_LOW_MASK ) + ( sum [ 0 ] >> 44 );
	sum [ 0 ] &= POLY1305_LOW_MASK;
	sum [ 2 ] = static_cast < uint64_t > ( third ) & POLY1305_HIGH_MASK;

}

void stock::poly1305::add ( const void* data, int64_t size ) {

	const uint8_t* from = static_cast < const uint8_t* > ( data );

	while ( size > 0 ) {

		if ( waiting == 0 && size >= POLY1305_BLOCK_BYTES ) {

			step ( from, 1 );
			from += POLY1305_BLOCK_BYTES;
			size -= POLY1305_BLOCK_BYTES;

			continue;

		}

		held [ waiting++ ] = *from++;
		size--;

		if ( waiting == POLY1305_BLOCK_BYTES ) {

			step ( held, 1 );
			waiting = 0;

		}

	}

}

void stock::poly1305::fill ( ) {

	if ( waiting == 0 )
		return;

	while ( waiting < POLY1305_BLOCK_BYTES )
		held [ waiting++ ] = 0;

	step ( held, 1 );
	waiting = 0;

}

void stock::poly1305::finish ( uint8_t* out ) {

	if ( waiting > 0 ) {

		held [ waiting++ ] = 1;

		while ( waiting < POLY1305_BLOCK_BYTES )
			held [ waiting++ ] = 0;

		step ( held, 0 );

	}

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		sum [ 1 ] += sum [ 0 ] >> 44;
		sum [ 0 ] &= POLY1305_LOW_MASK;
		sum [ 2 ] += sum [ 1 ] >> 44;
		sum [ 1 ] &= POLY1305_LOW_MASK;
		sum [ 0 ] += ( sum [ 2 ] >> 42 ) * 5;
		sum [ 2 ] &= POLY1305_HIGH_MASK;

	}

	sum [ 1 ] += sum [ 0 ] >> 44;
	sum [ 0 ] &= POLY1305_LOW_MASK;

	uint64_t less [ 3 ] = { };

	less [ 0 ] = sum [ 0 ] + 5;
	less [ 1 ] = sum [ 1 ] + ( less [ 0 ] >> 44 );
	less [ 0 ] &= POLY1305_LOW_MASK;
	less [ 2 ] = sum [ 2 ] + ( less [ 1 ] >> 44 );
	less [ 1 ] &= POLY1305_LOW_MASK;

	uint64_t take = 0ull - ( less [ 2 ] >> 42 );

	less [ 2 ] &= POLY1305_HIGH_MASK;

	for ( int32_t i = 0; i < 3; i++ )
		sum [ i ] = ( sum [ i ] & ~take ) | ( less [ i ] & take );

	uint64_t low = sum [ 0 ] | ( sum [ 1 ] << 44 );
	uint64_t high = ( sum [ 1 ] >> 20 ) | ( sum [ 2 ] << 24 );
	uint128_t whole = static_cast < uint128_t > ( low ) + pad [ 0 ];

	write_le64 ( out, static_cast < uint64_t > ( whole ) );
	write_le64 ( out + 8, high + pad [ 1 ] + static_cast < uint64_t > ( whole >> 64 ) );
	*this = poly1305 ( );

}