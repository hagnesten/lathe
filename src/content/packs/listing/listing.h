#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/ids/ids.h"

#define BILLET_ENDING ".billet"
#define BILLET_MARK 0x314C4C4942454854ull
#define BILLET_HEAD 48
#define BILLET_BLOCK_LEAST 65536
#define BILLET_BLOCK_MOST 524288
#define BILLET_CUT_BITS 17
#define BILLET_BLOCK_BYTES 32
#define BILLET_LIST_MOST 0x20000000ll
#define BILLET_FILE_MOST 0x7ffffff0ll

namespace content {

	struct billet_block {

		uint64_t first = 0;
		uint64_t second = 0;
		int64_t from = 0;
		uint32_t packed = 0;
		uint32_t raw = 0;

	};

	struct billet_entry {

		stock::text path;
		asset_id id;
		uint64_t hash = 0;
		int64_t size = 0;
		int32_t first = 0;
		int32_t count = 0;
		bool gone = false;

	};

	struct billet_list {

		stock::list < billet_block > blocks;
		stock::list < billet_entry > entries;
		uint64_t below = 0;
		uint64_t hash = 0;

	};

	int32_t billet_cut ( const uint8_t* bytes, int32_t size, const uint64_t* turns );

	void billet_turns ( uint64_t* out );

	uint64_t billet_hash ( const uint8_t* bytes, int64_t size, uint64_t& second );

	stock::text billet_key ( const stock::text& path );

	bool billet_path_fits ( const stock::text& path );

	void billet_list_write ( billet_list& list, int64_t at, stock::list < uint8_t >& out, uint8_t* head );

	bool billet_list_read ( const uint8_t* bytes, int64_t size, billet_list& out );

}