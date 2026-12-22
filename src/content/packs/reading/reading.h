#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "stock/codecs/pressing/pressing.h"
#include "os/files/mapping/mapping.h"
#include "content/packs/listing/listing.h"

namespace content {

	struct billet {

		os::file_map file;
		billet_list list;
		stock::table < stock::text, int32_t > paths;
		stock::table < asset_id, int32_t > ids;
		stock::table < uint64_t, int32_t > blocks;
		const billet* below = nullptr;
		stock::text part;

	};

	bool billet_open ( const stock::text& path, const billet* below, billet& out, stock::text& why );

	bool billet_follows ( const billet* below, uint64_t hash );

	const billet_entry* billet_find ( const billet& in, const stock::text& path );

	const uint8_t* billet_block_at ( const billet& in, const billet_block& wanted, uint32_t& packed );

	bool billet_block_read ( const billet& in, const billet_block& wanted, uint8_t* to, stock::press_room& room );

	bool billet_load ( const billet& from, const billet_entry& entry, stock::list < uint8_t >& out );

}