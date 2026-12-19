#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/codecs/sha/sha.h"

#define HMAC_BLOCK 64

namespace stock {

	struct hmac_sha256 {

		sha256 inner;
		uint8_t outer_key [ HMAC_BLOCK ] = { };

		void start ( const void* key, int64_t size );

		void add ( const void* data, int64_t size );

		void finish ( uint8_t* out );

	};

	void hmac_sha256_of ( const void* key, int64_t key_size, const void* data, int64_t size, uint8_t* out );

}