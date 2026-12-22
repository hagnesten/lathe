#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/network/addresses/addresses.h"
#include "net/transport/packets/packets.h"

#define HANDSHAKE_SECRET_BYTES 32
#define HANDSHAKE_WINDOW 10000000000ll
#define HANDSHAKE_LABEL "lathe transport 1"
#define HANDSHAKE_PROOF_NUMBER 0xFFFFFFFFFFFFFFFFull

namespace net {

	struct handshake_script {

		uint64_t protocol = 0;
		uint32_t version = 0;
		uint64_t salt = 0;
		uint8_t client [ PACKETS_KEY_BYTES ] = { };
		uint8_t server [ PACKETS_KEY_BYTES ] = { };
		uint8_t fresh [ PACKETS_KEY_BYTES ] = { };

	};

	struct handshake_keys {

		uint8_t sending [ PACKETS_KEY_BYTES ] = { };
		uint8_t receiving [ PACKETS_KEY_BYTES ] = { };

	};

	void handshake_token ( const uint8_t* secret, const os::net_address& from, uint64_t salt, int64_t window, uint8_t* out );

	bool handshake_token_fine ( const uint8_t* secret, const os::net_address& from, uint64_t salt, int64_t now, const uint8_t* token );

	bool handshake_server_keys ( const handshake_script& said, const uint8_t* identity, const uint8_t* fresh_secret, handshake_keys& out );

	bool handshake_client_keys ( const handshake_script& said, const uint8_t* secret, handshake_keys& out );

	void handshake_derive ( const handshake_script& said, const uint8_t* shared, uint8_t* to_server, uint8_t* to_client );

	void handshake_proof ( const uint8_t* key, uint16_t slot, uint8_t* tag );

	bool handshake_key_given ( const uint8_t* key );

	bool handshake_key_read ( const char* letters, uint8_t* out );

}