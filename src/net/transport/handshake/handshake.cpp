#include "net/transport/handshake/handshake.h"
#include "stock/codecs/hmac/hmac.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

void net::handshake_token ( const uint8_t* secret, const os::net_address& from, uint64_t salt, int64_t window, uint8_t* out ) {

	uint8_t facts [ 40 ] = { };
	uint8_t full [ SHA256_SIZE ] = { };

	facts [ 0 ] = static_cast < uint8_t > ( from.family );
	stock::write_le16 ( facts + 2, from.port );
	stock::write_le32 ( facts + 4, from.scope );
	stock::bytes_copy ( facts + 8, from.bytes, 16 );
	stock::write_le64 ( facts + 24, salt );
	stock::write_le64 ( facts + 32, static_cast < uint64_t > ( window ) );
	stock::hmac_sha256_of ( secret, HANDSHAKE_SECRET_BYTES, facts, 40, full );
	stock::bytes_copy ( out, full, PACKETS_TOKEN_BYTES );

}

bool net::handshake_token_fine ( const uint8_t* secret, const os::net_address& from, uint64_t salt, int64_t now, const uint8_t* token ) {

	int64_t window = now / HANDSHAKE_WINDOW;

	for ( int64_t back = 0; back < 2; back++ ) {

		uint8_t wanted [ PACKETS_TOKEN_BYTES ] = { };

		handshake_token ( secret, from, salt, window - back, wanted );

		if ( handshake_same ( wanted, token, PACKETS_TOKEN_BYTES ) )
			return true;

	}

	return false;

}

bool net::handshake_same ( const uint8_t* a, const uint8_t* b, int32_t size ) {

	uint8_t differ = 0;

	for ( int32_t i = 0; i < size; i++ )
		differ |= static_cast < uint8_t > ( a [ i ] ^ b [ i ] );

	return differ == 0;

}