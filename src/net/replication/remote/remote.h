#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "net/replication/catalog/catalog.h"
#include "net/replication/states/states.h"
#include "net/replication/guessing/guessing.h"
#include "net/sessions/rights/rights.h"

#define REMOTE_SYSTEM "lathe_net_events"
#define REMOTE_EVENTS_MOST 1024

namespace net {

	struct remote_out {

		int32_t event = CATALOG_NONE;
		int32_t target = -1;
		int64_t tick = -1;
		bool unreliable = false;
		stock::list < uint8_t > bytes;

	};

	struct remote_box {

		const net_catalog* catalog = nullptr;
		const id_map* ids = nullptr;
		uint8_t flow = TYPES_FLOW_NONE;
		bool muted = false;
		int64_t tick = 0;
		guess_book guesses;
		stock::list < remote_out > out;
		int64_t sent = 0;
		int64_t received = 0;
		int64_t refused = 0;

	};

	void remote_add ( world::schedule& plan, remote_box* box );

	void remote_capture ( world::system_context& context );

	void remote_write ( const remote_out& one, stock::pack_writer& out );

	bool remote_read ( stock::pack_reader& in, world::world& into, remote_box& box, int32_t sender, const rights_held* holds = nullptr );

	void remote_links ( const world::world& in, const world::type_record& record, uint8_t* cell, int32_t base, const id_map& ids, bool outward );

}