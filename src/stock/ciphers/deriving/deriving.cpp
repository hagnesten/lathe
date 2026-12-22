#include "stock/ciphers/deriving/deriving.h"
#include "stock/codecs/hmac/hmac.h"

bool stock::deriving_expand ( const uint8_t* key, const void* facts, int64_t facts_size, uint8_t* out, int32_t size ) {

	if ( size < 0 || size > DERIVING_MOST )
		return false;

	uint8_t last [ DERIVING_KEY_BYTES ] = { };
	int32_t made = 0;

	for ( uint8_t round = 1; made < size; round++ ) {

		hmac_sha256 one;

		one.start ( key, DERIVING_KEY_BYTES );

		if ( round > 1 )
			one.add ( last, DERIVING_KEY_BYTES );

		one.add ( facts, facts_size );
		one.add ( &round, 1 );
		one.finish ( last );

		for ( int32_t i = 0; i < DERIVING_KEY_BYTES && made < size; i++ )
			out [ made++ ] = last [ i ];

	}

	return true;

}