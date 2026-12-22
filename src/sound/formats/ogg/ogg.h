#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define OGG_HEADER 27
#define OGG_POLY 0x04C11DB7u
#define OGG_CONTINUED 0x01u
#define OGG_FIRST 0x02u
#define OGG_LAST 0x04u
#define OGG_FILE_MOST 1073741824ll

namespace sound {

	struct ogg_packet {

		int64_t from = 0;
		int32_t size = 0;
		int64_t granule = -1;

	};

	struct ogg_stream {

		stock::list < uint8_t > bytes;
		stock::list < ogg_packet > packets;
		uint32_t serial = 0;
		int64_t last_granule = -1;
		int32_t pages = 0;
		int32_t bad_pages = 0;
		bool ended = false;

	};

	struct ogg_pager {

		bool chosen = false;
		bool open = false;
		bool ended = false;
		uint32_t serial = 0;
		ogg_packet growing;

	};

	uint32_t ogg_crc ( const uint8_t* bytes, int64_t size, uint32_t crc );

	uint32_t ogg_page_crc ( const uint8_t* page, int64_t size );

	int64_t ogg_find ( const uint8_t* bytes, int64_t size, int64_t from );

	bool ogg_take ( ogg_pager& pager, const uint8_t* page, stock::list < uint8_t >& bytes, stock::list < ogg_packet >& packets );

	bool ogg_read ( const uint8_t* bytes, int64_t size, ogg_stream& out, stock::text& why );

}