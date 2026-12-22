#pragma once

#include "stock/essentials/integers/integers.h"

#define XXHASH_FIRST 0x9E3779B185EBCA87ull
#define XXHASH_SECOND 0xC2B2AE3D27D4EB4Full
#define XXHASH_THIRD 0x165667B19E3779F9ull
#define XXHASH_FOURTH 0x85EBCA77C2B2AE63ull
#define XXHASH_FIFTH 0x27D4EB2F165667C5ull

namespace stock {

	uint64_t xxhash_turn ( uint64_t value, int32_t bits );

	uint64_t xxhash_round ( uint64_t lane, uint64_t word );

	uint64_t xxhash_64 ( const uint8_t* bytes, int64_t size );

}