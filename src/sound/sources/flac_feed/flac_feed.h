#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/formats/flac/reading/reading.h"

#define FLAC_FEED_MARK_EVERY 262144

namespace sound {

	struct flac_feed_mark {

		int64_t frame = 0;
		int64_t bits = 0;

	};

	struct flac_feed {

		stock::list < uint8_t > bytes;
		flac_facts facts;
		flac_block block;
		stock::list < flac_feed_mark > marks;
		bit_reader from;
		int64_t block_at = 0;
		int32_t used = 0;

	};

	bool flac_feed_open ( flac_feed& feed, stock::list < uint8_t >& bytes, stock::text& why );

	bool flac_feed_next ( flac_feed& feed );

	void flac_feed_seek ( flac_feed& feed, int64_t frame );

	int32_t flac_feed_read ( flac_feed& feed, float* const* planes, int32_t count );

}