#pragma once

#include "stock/essentials/integers/integers.h"

#define CHACHA_KEY_BYTES 32
#define CHACHA_NONCE_BYTES 12
#define CHACHA_BLOCK_BYTES 64
#define CHACHA_LANES 4

namespace stock {

	struct chacha20 {

		uint32_t state [ 16 ] = { };

		void start ( const uint8_t* key, const uint8_t* nonce, uint32_t counter );

		void block ( uint8_t* out );

		void blocks ( uint8_t* out );

		void apply ( const uint8_t* from, uint8_t* to, int64_t size );

	};

	void chacha20_quarter ( uint32_t* words, int32_t a, int32_t b, int32_t c, int32_t d );

	void chacha20_quarters ( uint32_t ( &words ) [ 16 ] [ CHACHA_LANES ], int32_t a, int32_t b, int32_t c, int32_t d );

}