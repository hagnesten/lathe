#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"
#include "world/world/world.h"
#include "net/replication/mirror/mirror.h"
#include "net/replication/publisher/publisher.h"

#define VOLUMES_BYTES 8192

namespace net {

	struct volume_told {

		int32_t slot = -1;
		int32_t next = 0;
		stock::list < uint64_t > marks;

	};

	struct volume_row {

		uint32_t net = 0;
		int32_t row = -1;
		world::entity local;
		bool seen = false;
		uint64_t mark = 0;
		stock::list < uint64_t > first;
		stock::list < uint64_t > marks;
		stock::list < volume_told > told;

	};

	struct volume_book {

		stock::list < volume_row > rows;
		int64_t sent = 0;
		int64_t bytes = 0;

	};

	void volumes_look ( volume_book& of, const publisher& from, const world::world& in );

	bool volumes_first ( const world::world& in, world::entity one, stock::list < uint64_t >& marks );

	void volumes_tell ( volume_book& of, const publisher& from, const world::world& in, int32_t slot, int32_t most, stock::list < stock::pack_writer >& out );

	bool volumes_take ( mirror& of, world::world& in, const uint8_t* bytes, int32_t size );

}