#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define HASH_FIRST 0xA0761D6478BD642Full
#define HASH_SECOND 0xE7037ED1A0B428DBull
#define HASH_THIRD 0x8EBC6AF09C88C6E3ull
#define HASH_FOURTH 0x589965CC75374CC3ull

namespace stock {

	uint64_t hash_fold ( uint64_t a, uint64_t b );

	uint64_t hash_word ( const uint8_t* at, int64_t size );

	uint64_t hash_bytes ( const void* bytes, int64_t size, uint64_t seed = 0 );

	uint64_t hash_of ( uint64_t value );

	uint64_t hash_of ( int64_t value );

	uint64_t hash_of ( uint32_t value );

	uint64_t hash_of ( int32_t value );

	uint64_t hash_of ( const text& value );

	uint64_t hash_of ( const char* value );

}