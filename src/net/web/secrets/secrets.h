#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/ciphers/counting/counting.h"
#include "stock/ciphers/sealing/sealing.h"
#include "stock/codecs/sha/sha.h"
#include "stock/containers/list/list.h"

#define SECRETS_BYTES SHA256_SIZE
#define SECRETS_NONCE_BYTES 12
#define SECRETS_TAG_BYTES 16
#define SECRETS_HEADER_BYTES 5
#define SECRETS_PLAIN_MOST 16384
#define SECRETS_RECORD_MOST ( SECRETS_PLAIN_MOST + 256 )
#define SECRETS_LABEL_MOST 64

namespace net {

	enum class secure_suite : uint16_t {

		AES_128 = 0x1301,
		CHACHA_20 = 0x1303

	};

	enum class record_kind : uint8_t {

		CHANGE = 20,
		ALERT = 21,
		HANDSHAKE = 22,
		DATA = 23

	};

	struct traffic_secret {

		secure_suite suite = secure_suite::CHACHA_20;
		uint8_t secret [ SECRETS_BYTES ] = { };
		uint8_t key [ SEALING_KEY_BYTES ] = { };
		uint8_t nonce [ SECRETS_NONCE_BYTES ] = { };
		stock::aes_counting counting;
		uint64_t records = 0;
		bool on = false;

		void start ( secure_suite with, const uint8_t* from );

		void update ( );

		void next_nonce ( uint8_t* out );

		void close ( record_kind kind, const uint8_t* bytes, int32_t size, stock::list < uint8_t >& out );

		bool open ( const uint8_t* header, uint8_t* bytes, int32_t& size, record_kind& kind );

	};

	void secrets_extract ( const uint8_t* salt, const uint8_t* given, uint8_t* out );

	void secrets_expand ( const uint8_t* secret, const char* label, const uint8_t* facts, int32_t facts_size, uint8_t* out, int32_t size );

	void secrets_derive ( const uint8_t* secret, const char* label, const stock::sha256& said, uint8_t* out );

	void secrets_finished ( const uint8_t* secret, const stock::sha256& said, uint8_t* out );

	void secrets_header ( record_kind kind, int32_t size, stock::list < uint8_t >& out );

}