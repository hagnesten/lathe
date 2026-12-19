#include "stock/codecs/hmac/hmac.h"
#include "stock/memory/bytes/bytes.h"

void stock::hmac_sha256::start ( const void* key, int64_t size ) {

	uint8_t block [ HMAC_BLOCK ] = { };
	uint8_t inner_key [ HMAC_BLOCK ] = { };

	if ( size > HMAC_BLOCK )
		sha256_of ( key, size, block );
	else if ( size > 0 )
		bytes_copy ( block, key, size );

	for ( int32_t i = 0; i < HMAC_BLOCK; i++ ) {

		inner_key [ i ] = static_cast < uint8_t > ( block [ i ] ^ 0x36 );
		outer_key [ i ] = static_cast < uint8_t > ( block [ i ] ^ 0x5C );

	}

	inner = sha256 ( );
	inner.add ( inner_key, HMAC_BLOCK );

}

void stock::hmac_sha256::add ( const void* data, int64_t size ) {

	inner.add ( data, size );

}

void stock::hmac_sha256::finish ( uint8_t* out ) {

	uint8_t middle [ SHA256_SIZE ] = { };
	sha256 outer;

	inner.finish ( middle );
	outer.add ( outer_key, HMAC_BLOCK );
	outer.add ( middle, SHA256_SIZE );
	outer.finish ( out );

}

void stock::hmac_sha256_of ( const void* key, int64_t key_size, const void* data, int64_t size, uint8_t* out ) {

	hmac_sha256 made;

	made.start ( key, key_size );
	made.add ( data, size );
	made.finish ( out );

}