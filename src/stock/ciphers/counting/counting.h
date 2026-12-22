#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/ciphers/aes/aes.h"

#define COUNTING_NONCE_BYTES 12
#define COUNTING_TAG_BYTES 16
#define COUNTING_BITS 128

namespace stock {

	struct aes_counting {

		aes128 cipher;
		uint64_t high [ COUNTING_BITS ] = { };
		uint64_t low [ COUNTING_BITS ] = { };

		void start ( const uint8_t* key );

		void close ( const uint8_t* nonce, const uint8_t* seen, int64_t seen_size, uint8_t* bytes, int64_t size, uint8_t* tag ) const;

		bool open ( const uint8_t* nonce, const uint8_t* seen, int64_t seen_size, uint8_t* bytes, int64_t size, const uint8_t* tag ) const;

		void apply ( const uint8_t* nonce, uint8_t* bytes, int64_t size ) const;

		void sign ( const uint8_t* nonce, const uint8_t* seen, int64_t seen_size, const uint8_t* bytes, int64_t size, uint8_t* tag ) const;

		void gather ( uint64_t* sum, const uint8_t* bytes, int64_t size ) const;

		void multiply ( uint64_t* sum ) const;

	};

}