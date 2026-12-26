#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/sources/supply/supply.h"
#include "sound/formats/ogg/ogg.h"
#include "sound/formats/opus/reading/reading.h"
#include "sound/formats/vorbis/decoding/decoding.h"

#define OGG_FEED_WINDOW 65536
#define OGG_FEED_TRIES 16
#define OGG_FEED_HEADS 3
#define OGG_FEED_OPUS_HEADS 2
#define OGG_FEED_OPUS_LEAD 15360

namespace sound {

	struct ogg_feed {

		ogg_pager pager;
		stock::list < uint8_t > bytes;
		stock::list < ogg_packet > packets;
		stock::list < uint8_t > page;
		stock::list < uint8_t > look;
		vorbis_decoder decoder;
		opus_reading reading;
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
		int64_t origin = 0;
		bool opus = false;
		bool done = false;

	};

	bool ogg_feed_open ( ogg_feed& feed, const supply& from, stock::text& why );

	bool ogg_feed_heads ( ogg_feed& feed, const supply& from, int32_t count );

	bool ogg_feed_open_opus ( ogg_feed& feed, const supply& from, stock::text& why );

	stock::list < stock::list < float > >& ogg_feed_planes ( ogg_feed& feed );

	int32_t ogg_feed_ready ( ogg_feed& feed );

	int64_t ogg_feed_decoded ( const ogg_feed& feed );

	int64_t ogg_feed_sync ( ogg_feed& feed, const supply& from, int64_t start );

	bool ogg_feed_page ( ogg_feed& feed, const supply& from, int64_t& page_at, int64_t& granule );

	bool ogg_feed_take ( ogg_feed& feed, const supply& from, int64_t& granule );

	void ogg_feed_decode ( ogg_feed& feed );

	bool ogg_feed_more ( ogg_feed& feed, const supply& from );

	int32_t ogg_feed_read ( ogg_feed& feed, const supply& from, float* const* planes, int32_t count );

	void ogg_feed_rewind ( ogg_feed& feed, int64_t page_at );

	void ogg_feed_seek ( ogg_feed& feed, const supply& from, int64_t wanted );

	int64_t ogg_feed_find ( ogg_feed& feed, const supply& from, int64_t frame );

	void ogg_feed_tail ( ogg_feed& feed, const supply& from );

	void ogg_feed_compact ( ogg_feed& feed );

	void ogg_feed_drop ( ogg_feed& feed );

}