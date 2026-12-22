#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/kinds/kinds.h"

#define CACHE_FOLDER ".lathe/cache"
#define CACHE_ENDING ".cooked"
#define CACHE_IGNORE "*\n"
#define CACHE_COOKS 1
#define CACHE_HEAD 8
#define CACHE_BYTES_MOST 0x100000000ll

namespace content {

	struct cache_key {

		uint64_t high = 0;
		uint64_t low = 0;

		bool operator == ( const cache_key& other ) const {

			return high == other.high && low == other.low;

		}

	};

	inline uint64_t hash_of ( const cache_key& key ) {

		return key.high ^ key.low * 0x9E3779B97F4A7C15ull;

	}

	struct cache_file {

		stock::text path;
		int64_t size = 0;
		int64_t modified = 0;

	};

	cache_key cache_key_of ( const uint8_t* bytes, int64_t size, asset_kind kind, const stock::text& words );

	stock::text cache_path ( const stock::text& folder, const cache_key& key );

	bool cache_load ( const stock::text& folder, const cache_key& key, stock::list < uint8_t >& out );

	void cache_ignore ( const stock::text& folder );

	bool cache_save ( const stock::text& folder, const cache_key& key, const stock::list < uint8_t >& bytes );

	int32_t cache_trim ( const stock::text& folder, int64_t most );

}