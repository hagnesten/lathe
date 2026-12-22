#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/tracked/module/module.h"
#include "sound/tracked/player/player.h"

#define TRACKED_FEED_SECONDS 3600

namespace sound {

	struct tracked_feed {

		tracked_song song;
		tracked_player player;
		int64_t frame = 0;
		int64_t last = 0;
		int64_t loop_start = 0;

		tracked_feed ( ) = default;

		tracked_feed ( const tracked_feed& ) = delete;

		tracked_feed& operator = ( const tracked_feed& ) = delete;

	};

	bool tracked_feed_open ( tracked_feed& feed, const stock::list < uint8_t >& bytes, int32_t rate, stock::text& why );

	void tracked_feed_measure ( tracked_feed& feed );

	void tracked_feed_seek ( tracked_feed& feed, int64_t frame, bool around );

	int32_t tracked_feed_read ( tracked_feed& feed, float* const* planes, int32_t count );

}