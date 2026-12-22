#pragma once

#include "stock/essentials/integers/integers.h"

#define POLY1305_KEY_BYTES 32
#define POLY1305_TAG_BYTES 16
#define POLY1305_BLOCK_BYTES 16
#define POLY1305_LOW_MASK 0xFFFFFFFFFFFull
#define POLY1305_HIGH_MASK 0x3FFFFFFFFFFull

namespace stock {

	struct poly1305 {

		uint64_t factor [ 3 ] = { };
		uint64_t sum [ 3 ] = { };
		uint64_t pad [ 2 ] = { };
		uint8_t held [ POLY1305_BLOCK_BYTES ] = { };
		int32_t waiting = 0;

		void start ( const uint8_t* key );

		void add ( const void* data, int64_t size );

		void fill ( );

		void step ( const uint8_t* block, uint64_t top );

		void finish ( uint8_t* out );

	};

}