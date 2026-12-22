#include "stock/ciphers/sealing/sealing.h"
#include "stock/ciphers/chacha/chacha.h"
#include "stock/ciphers/poly1305/poly1305.h"
#include "stock/essentials/endian/endian.h"

void stock::sealing_tag ( const uint8_t* key, const uint8_t* nonce, const uint8_t* seen, int64_t seen_size, const uint8_t* hidden, int64_t size, uint8_t* tag ) {

	chacha20 stream;
	poly1305 check;
	uint8_t first [ CHACHA_BLOCK_BYTES ] = { };
	uint8_t sizes [ 16 ] = { };

	stream.start ( key, nonce, 0 );
	stream.block ( first );
	check.start ( first );
	check.add ( seen, seen_size );
	check.fill ( );
	check.add ( hidden, size );
	check.fill ( );
	write_le64 ( sizes, static_cast < uint64_t > ( seen_size ) );
	write_le64 ( sizes + 8, static_cast < uint64_t > ( size ) );
	check.add ( sizes, 16 );
	check.finish ( tag );

}

void stock::sealing_close ( const uint8_t* key, const uint8_t* nonce, const uint8_t* seen, int64_t seen_size, uint8_t* bytes, int64_t size, uint8_t* tag ) {

	chacha20 stream;

	stream.start ( key, nonce, 1 );
	stream.apply ( bytes, bytes, size );
	sealing_tag ( key, nonce, seen, seen_size, bytes, size, tag );

}

bool stock::sealing_open ( const uint8_t* key, const uint8_t* nonce, const uint8_t* seen, int64_t seen_size, uint8_t* bytes, int64_t size, const uint8_t* tag ) {

	uint8_t wanted [ SEALING_TAG_BYTES ] = { };

	sealing_tag ( key, nonce, seen, seen_size, bytes, size, wanted );

	if ( !sealing_same ( wanted, tag, SEALING_TAG_BYTES ) )
		return false;

	chacha20 stream;

	stream.start ( key, nonce, 1 );
	stream.apply ( bytes, bytes, size );

	return true;

}

bool stock::sealing_same ( const uint8_t* a, const uint8_t* b, int32_t size ) {

	uint8_t differ = 0;

	for ( int32_t i = 0; i < size; i++ )
		differ |= static_cast < uint8_t > ( a [ i ] ^ b [ i ] );

	return differ == 0;

}

void stock::sealing_nonce ( uint64_t number, uint8_t* out ) {

	write_le32 ( out, 0 );
	write_le64 ( out + 4, number );

}