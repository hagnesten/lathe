#include "stock/codecs/hashing/hashing.h"

uint64_t stock::hash_fold ( uint64_t a, uint64_t b ) {

	unsigned __int128 product = static_cast < unsigned __int128 > ( a ) * b;

	return static_cast < uint64_t > ( product ) ^ static_cast < uint64_t > ( product >> 64 );

}

uint64_t stock::hash_word ( const uint8_t* at, int64_t size ) {

	uint64_t word = 0;

	for ( int64_t i = 0; i < size && i < 8; i++ )
		word |= static_cast < uint64_t > ( at [ i ] ) << ( i * 8 );

	return word;

}

uint64_t stock::hash_bytes ( const void* bytes, int64_t size, uint64_t seed ) {

	const uint8_t* at = static_cast < const uint8_t* > ( bytes );
	int64_t total = size > 0 && at ? size : 0;
	int64_t left = total;
	uint64_t state = seed ^ hash_fold ( seed ^ HASH_FIRST, HASH_SECOND );

	while ( left > 16 ) {

		state = hash_fold ( hash_word ( at, 8 ) ^ HASH_SECOND, hash_word ( at + 8, 8 ) ^ state );
		at += 16;
		left -= 16;

	}

	uint64_t low = hash_word ( at, left );
	uint64_t high = left > 8 ? hash_word ( at + 8, left - 8 ) : 0;

	state = hash_fold ( low ^ HASH_SECOND, high ^ state ^ HASH_THIRD );

	return hash_fold ( state ^ HASH_FIRST, static_cast < uint64_t > ( total ) ^ HASH_FOURTH );

}

uint64_t stock::hash_of ( uint64_t value ) {

	value ^= value >> 33;
	value *= 0xFF51AFD7ED558CCDull;
	value ^= value >> 33;
	value *= 0xC4CEB9FE1A85EC53ull;

	return value ^ ( value >> 33 );

}

uint64_t stock::hash_of ( int64_t value ) {

	return hash_of ( static_cast < uint64_t > ( value ) );

}

uint64_t stock::hash_of ( uint32_t value ) {

	return hash_of ( static_cast < uint64_t > ( value ) );

}

uint64_t stock::hash_of ( int32_t value ) {

	return hash_of ( static_cast < uint64_t > ( static_cast < uint32_t > ( value ) ) );

}

uint64_t stock::hash_of ( const text& value ) {

	return hash_bytes ( value.get ( ), value.size ( ) );

}

uint64_t stock::hash_of ( const char* value ) {

	return hash_bytes ( value, value ? length ( value ) : 0 );

}