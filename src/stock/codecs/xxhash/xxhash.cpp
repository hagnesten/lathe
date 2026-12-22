#include "stock/codecs/xxhash/xxhash.h"
#include "stock/essentials/endian/endian.h"

uint64_t stock::xxhash_turn ( uint64_t value, int32_t bits ) {

	return ( value << bits ) | ( value >> ( 64 - bits ) );

}

uint64_t stock::xxhash_round ( uint64_t lane, uint64_t word ) {

	return xxhash_turn ( lane + word * XXHASH_SECOND, 31 ) * XXHASH_FIRST;

}

uint64_t stock::xxhash_64 ( const uint8_t* bytes, int64_t size ) {

	const uint8_t* end = bytes + size;
	uint64_t hash = XXHASH_FIFTH;

	if ( size >= 32 ) {

		uint64_t lanes [ 4 ] = { XXHASH_FIRST + XXHASH_SECOND, XXHASH_SECOND, 0, 0ull - XXHASH_FIRST };

		for ( ; end - bytes >= 32; bytes += 32 )
			for ( int32_t i = 0; i < 4; i++ )
				lanes [ i ] = xxhash_round ( lanes [ i ], read_le64 ( bytes + i * 8 ) );

		hash = xxhash_turn ( lanes [ 0 ], 1 ) + xxhash_turn ( lanes [ 1 ], 7 ) + xxhash_turn ( lanes [ 2 ], 12 ) + xxhash_turn ( lanes [ 3 ], 18 );

		for ( uint64_t lane : lanes )
			hash = ( hash ^ xxhash_round ( 0, lane ) ) * XXHASH_FIRST + XXHASH_FOURTH;

	}

	hash += static_cast < uint64_t > ( size );

	for ( ; end - bytes >= 8; bytes += 8 )
		hash = xxhash_turn ( hash ^ xxhash_round ( 0, read_le64 ( bytes ) ), 27 ) * XXHASH_FIRST + XXHASH_FOURTH;

	if ( end - bytes >= 4 ) {

		hash = xxhash_turn ( hash ^ ( read_le32 ( bytes ) * XXHASH_FIRST ), 23 ) * XXHASH_SECOND + XXHASH_THIRD;
		bytes += 4;

	}

	for ( ; bytes < end; bytes++ )
		hash = xxhash_turn ( hash ^ ( *bytes * XXHASH_FIFTH ), 11 ) * XXHASH_FIRST;

	hash = ( hash ^ ( hash >> 33 ) ) * XXHASH_SECOND;
	hash = ( hash ^ ( hash >> 29 ) ) * XXHASH_THIRD;

	return hash ^ ( hash >> 32 );

}