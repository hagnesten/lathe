#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/formats/mp3/reading/reading.h"

#define MP3_FEED_LEAD 2

namespace sound {

	struct mp3_feed {

		stock::list < uint8_t > bytes;
		stock::list < int32_t > places;
		mp3_reader* reader = nullptr;
		mp3_frame like;
		mp3_trim trim;
		float samples [ 2 ] [ MP3_LINES * 2 ] = { };
		int64_t total = 0;
		int32_t each = 0;
		int32_t next = 0;
		int32_t have = 0;
		int32_t used = 0;

		mp3_feed ( ) = default;

		mp3_feed ( const mp3_feed& ) = delete;

		mp3_feed& operator = ( const mp3_feed& ) = delete;

		~mp3_feed ( );

	};

	void mp3_feed_close ( mp3_feed& feed );

	bool mp3_feed_open ( mp3_feed& feed, stock::list < uint8_t >& bytes, stock::text& why );

	bool mp3_feed_next ( mp3_feed& feed );

	void mp3_feed_seek ( mp3_feed& feed, int64_t frame );

	int32_t mp3_feed_read ( mp3_feed& feed, float* const* planes, int32_t count );

}