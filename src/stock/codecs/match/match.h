#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define MATCH_HASH_BITS_LEAST 10
#define MATCH_HASH_BITS_MOST 17
#define MATCH_HASH_SCALE 2654435761u

namespace stock {

	struct match_finder {

		const uint8_t* data = nullptr;
		int32_t size = 0;
		int32_t window = 0;
		int32_t least = 0;
		int32_t most = 0;
		int32_t hashed = 0;
		int32_t placed = 0;
		int32_t hash_shift = 0;
		int32_t ring_mask = 0;
		list < int32_t > heads;
		list < int32_t > links;

		void begin ( const uint8_t* from, int32_t amount, int32_t reach, int32_t shortest, int32_t longest );

		uint32_t key ( int32_t at ) const;

		int32_t common ( int32_t early, int32_t late, int32_t limit ) const;

		void place ( int32_t upto );

		void skip ( int32_t upto );

		int32_t find ( int32_t at, int32_t& distance, int32_t beat, int32_t depth, int32_t enough );

	};

}