#include "net/transport/handshake/handshake.h"
#include "stock/ciphers/curve25519/curve25519.h"
#include "stock/ciphers/deriving/deriving.h"
#include "stock/ciphers/sealing/sealing.h"
#include "stock/codecs/hex/hex.h"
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

		if ( stock::sealing_same ( wanted, token, PACKETS_TOKEN_BYTES ) )
			return true;

	}

	return false;

}

bool net::handshake_server_keys ( const handshake_script& said, const uint8_t* identity, const uint8_t* fresh_secret, handshake_keys& out ) {

	uint8_t shared [ PACKETS_KEY_BYTES * 2 ] = { };

	if ( !stock::curve25519_shared ( fresh_secret, said.client, shared ) || !stock::curve25519_shared ( identity, said.client, shared + PACKETS_KEY_BYTES ) )
		return false;

	handshake_derive ( said, shared, out.receiving, out.sending );
	stock::bytes_zero ( shared, sizeof ( shared ) );

	return true;

}

bool net::handshake_client_keys ( const handshake_script& said, const uint8_t* secret, handshake_keys& out ) {

	uint8_t shared [ PACKETS_KEY_BYTES * 2 ] = { };

	if ( !stock::curve25519_shared ( secret, said.fresh, shared ) || !stock::curve25519_shared ( secret, said.server, shared + PACKETS_KEY_BYTES ) )
		return false;

	handshake_derive ( said, shared, out.sending, out.receiving );
	stock::bytes_zero ( shared, sizeof ( shared ) );

	return true;

}

void net::handshake_derive ( const handshake_script& said, const uint8_t* shared, uint8_t* to_server, uint8_t* to_client ) {

	uint8_t facts [ 20 + PACKETS_KEY_BYTES * 3 ] = { };
	uint8_t key [ DERIVING_KEY_BYTES ] = { };
	uint8_t made [ PACKETS_KEY_BYTES * 2 ] = { };

	stock::write_le64 ( facts, said.protocol );
	stock::write_le32 ( facts + 8, said.version );
	stock::write_le64 ( facts + 12, said.salt );
	stock::bytes_copy ( facts + 20, said.client, PACKETS_KEY_BYTES );
	stock::bytes_copy ( facts + 20 + PACKETS_KEY_BYTES, said.server, PACKETS_KEY_BYTES );
	stock::bytes_copy ( facts + 20 + PACKETS_KEY_BYTES * 2, said.fresh, PACKETS_KEY_BYTES );
	stock::hmac_sha256_of ( facts, sizeof ( facts ), shared, PACKETS_KEY_BYTES * 2, key );
	stock::deriving_expand ( key, HANDSHAKE_LABEL, sizeof ( HANDSHAKE_LABEL ) - 1, made, sizeof ( made ) );
	stock::bytes_copy ( to_server, made, PACKETS_KEY_BYTES );
	stock::bytes_copy ( to_client, made + PACKETS_KEY_BYTES, PACKETS_KEY_BYTES );

}

void net::handshake_proof ( const uint8_t* key, uint16_t slot, uint8_t* tag ) {

	uint8_t nonce [ SEALING_NONCE_BYTES ] = { };
	uint8_t facts [ 2 ] = { };

	stock::write_le16 ( facts, slot );
	stock::sealing_nonce ( HANDSHAKE_PROOF_NUMBER, nonce );
	stock::sealing_tag ( key, nonce, facts, sizeof ( facts ), nullptr, 0, tag );

}

bool net::handshake_key_given ( const uint8_t* key ) {

	uint8_t any = 0;

	for ( int32_t i = 0; i < PACKETS_KEY_BYTES; i++ )
		any |= key [ i ];

	return any != 0;

}

bool net::handshake_key_read ( const char* letters, uint8_t* out ) {

	stock::list < uint8_t > read;

	if ( stock::length ( letters ) != PACKETS_KEY_BYTES * 2 || !stock::hex_read ( letters, PACKETS_KEY_BYTES * 2, read ) )
		return false;

	stock::bytes_copy ( out, read.data ( ), PACKETS_KEY_BYTES );

	return handshake_key_given ( out );

}