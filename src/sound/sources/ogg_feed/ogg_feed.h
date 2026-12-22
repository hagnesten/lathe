#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/files/files/files.h"
#include "sound/formats/ogg/ogg.h"
#include "sound/formats/vorbis/decoding/decoding.h"

#define OGG_FEED_WINDOW 65536
#define OGG_FEED_TRIES 16
#define OGG_FEED_HEADS 3

namespace sound {

	struct ogg_feed {

		ogg_pager pager;
		stock::list < uint8_t > bytes;
		stock::list < ogg_packet > packets;
		stock::list < uint8_t > page;
		stock::list < uint8_t > look;
		vorbis_decoder decoder;
		int32_t next = 0;
		int32_t heads = 0;
		int32_t pending = 0;
		uint32_t serial = 0;
		uint32_t page_serial = 0;
		int64_t file_size = 0;
		int64_t file_at = 0;
		int64_t total = -1;
		int64_t produced = 0;
		int64_t skip = 0;
		bool done = false;

	};

	bool ogg_feed_open ( ogg_feed& feed, const os::file& from, stock::text& why );

	int64_t ogg_feed_sync ( ogg_feed& feed, const os::file& from, int64_t start );

	bool ogg_feed_page ( ogg_feed& feed, const os::file& from, int64_t& page_at, int64_t& granule );

	bool ogg_feed_take ( ogg_feed& feed, const os::file& from, int64_t& granule );

	void ogg_feed_decode ( ogg_feed& feed );

	bool ogg_feed_more ( ogg_feed& feed, const os::file& from );

	int32_t ogg_feed_read ( ogg_feed& feed, const os::file& from, float* const* planes, int32_t count );

	void ogg_feed_rewind ( ogg_feed& feed, int64_t page_at );

	void ogg_feed_seek ( ogg_feed& feed, const os::file& from, int64_t wanted );

	int64_t ogg_feed_find ( ogg_feed& feed, const os::file& from, int64_t frame );

	void ogg_feed_tail ( ogg_feed& feed, const os::file& from );

	void ogg_feed_compact ( ogg_feed& feed );

	void ogg_feed_drop ( ogg_feed& feed );

}