#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/codecs/packing/packing.h"
#include "world/world/world.h"
#include "net/replication/catalog/catalog.h"
#include "net/replication/states/states.h"
#include "net/replication/halting/halting.h"
#include "net/replication/sight/sight.h"

#define PUBLISHER_HISTORY 24
#define PUBLISHER_RECORDS 64
#define PUBLISHER_BASELINE_MOST 48
#define PUBLISHER_OWNED_WEIGHT 8.0
#define PUBLISHER_NEAR 10.0
#define PUBLISHER_KEEP 1.1
#define PUBLISHER_MISSES_MOST 8

namespace net {

	struct published_state {

		uint32_t snapshot = 0;
		entity_state state;

	};

	struct published_change {

		uint32_t from = 0;
		stock::pack_writer made;

	};

	struct published {

		uint32_t net = 0;
		world::entity local;
		bool alive = false;
		bool seen = false;
		bool part = false;
		int32_t above = -1;
		int32_t owner = -1;
		float priority = 1.0f;
		float distance = 0.0f;
		double place [ 3 ] = { };
		bool placed = false;
		stock::list < published_state > history;
		stock::list < published_change > changes;
		int32_t changes_made = 0;
		uint32_t changed_at = 0;
		int32_t table = -1;
		int32_t chunk = -1;
		figure_run acting;

	};

	struct viewer_entity {

		bool spawned = false;
		bool off = false;
		uint32_t baseline = 0;
		uint32_t epoch = 0;
		double waiting = 0.0;

	};

	struct snapshot_record {

		uint32_t snapshot = 0;
		bool used = false;
		stock::list < int32_t > included;

	};

	struct viewer {

		bool active = false;
		int32_t slot = -1;
		stock::list < viewer_entity > entities;
		stock::list < snapshot_record > records;
		uint32_t acked = 0;
		uint16_t answers = 0;
		double eye [ 3 ] = { };
		bool has_eye = false;
		int32_t row = SIGHT_NONE;
		float lead = 0.0f;
		int32_t last_bytes = 0;
		int32_t last_entities = 0;
		int32_t last_waiting = 0;
		int64_t spawned = 0;
		int64_t despawned = 0;

	};

	struct outgoing {

		int32_t slot = -1;
		stock::list < uint8_t > bytes;

	};

	struct publisher {

		net_catalog catalog;
		id_map ids;
		stock::list < published > entities;
		stock::table < uint32_t, int32_t > by_net;
		stock::list < int32_t > free_rows;
		uint32_t next_net = 1;
		bool numbered = false;
		uint32_t snapshot = 0;
		uint64_t captured_stamp = 0;
		float load = 0.0f;
		float relevance = 0.0f;
		lathe::flow flow;
		halting still;
		stock::list < viewer > viewers;
		stock::list < outgoing > reliable;
		stock::list < int32_t > order;
		stock::list < int32_t > held;
		stock::list < uint8_t > wanted;
		sight_book sight;

	};

	void publisher_start ( publisher& of, const world::world& in, int32_t slots );

	void publisher_join ( publisher& of, int32_t slot );

	void publisher_leave ( publisher& of, int32_t slot );

	void publisher_scan ( publisher& of, world::world& in );

	void publisher_tag ( published& one, const uint8_t* cell, bool part );

	void publisher_hold ( publisher& of, const world::world& in );

	void publisher_drop ( publisher& of, int32_t row );

	void publisher_capture ( publisher& of, const world::world& in, int64_t tick, double step );

	void publisher_stand ( published& one, const world::world& in );

	bool publisher_chunk_dirty ( const publisher& of, const world::world& in, int32_t table, int32_t chunk );

	void publisher_look ( publisher& of, world::world& in );

	void publisher_views ( publisher& of, const world::world& in, int32_t slot );

	void publisher_want ( publisher& of, const viewer& seen );

	void publisher_away ( publisher& of, viewer& seen, int32_t row );

	bool publisher_relevant ( publisher& of, int32_t row, const viewer& seen, bool was );

	int32_t publisher_hidden_by ( const publisher& of, int32_t slot, int32_t row );

	const stock::pack_writer& publisher_change ( const net_catalog& catalog, published& one, const published_state* base );

	int32_t publisher_write ( publisher& of, int32_t slot, int64_t server_tick, uint32_t input_ack, int32_t budget, stock::pack_writer& out );

	void publisher_ack ( publisher& of, int32_t slot, uint32_t newest, uint32_t bits );

	void publisher_ack_one ( publisher& of, viewer& seen, uint32_t snapshot );

	const published_state* publisher_state_at ( const published& one, uint32_t snapshot );

	published* publisher_find ( publisher& of, uint32_t net );

}