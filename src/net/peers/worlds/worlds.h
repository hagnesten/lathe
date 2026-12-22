#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "net/peers/frames/frames.h"

#define WORLDS_TABLES_MOST 65536
#define WORLDS_CHUNKS_MOST 4096
#define WORLDS_NAMED_MOST 6
#define WORLDS_LOOKS_MOST 4096

namespace net {

	struct peer_chunk {

		int32_t rows = 0;
		stock::list < uint64_t > written;

	};

	struct peer_table {

		stock::list < int32_t > types;
		stock::list < peer_chunk > chunks;

	};

	struct peer_world {

		peer_frame last;
		stock::list < peer_table > tables;
		stock::list < world::look > looks;
		stock::list < uint8_t > bytes;

	};

	void worlds_copy ( const world::world& from, peer_world& out );

	bool worlds_write ( const peer_world& of, stock::pack_writer& out );

	bool worlds_read ( stock::pack_reader& in, const net_catalog& catalog, peer_world& out );

	bool worlds_load ( const peer_world& from, world::world& into, stock::text& why );

	bool worlds_place ( const peer_table& from, int32_t index, world::world& into );

	stock::text worlds_name ( const world::world& a, const world::world& b );

	stock::text worlds_differ ( const world::world& in, const peer_world& mine, const peer_world& theirs );

}