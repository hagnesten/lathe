#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"

namespace world {

	struct snapshot_chunk {

		int32_t rows = 0;
		stock::list < uint8_t > bytes;
		stock::list < uint64_t > written;

	};

	struct snapshot_table {

		stock::list < int32_t > types;
		stock::list < snapshot_chunk > chunks;

	};

	struct snapshot {

		uint64_t tick = 0;
		entity_table entities;
		stock::list < snapshot_table > tables;
		stock::list < world_resource > resources;
		stock::list < event_queue > events;
		stock::list < look > looks;
		store data;

	};

	struct diff_entry {

		int32_t table = 0;
		int32_t chunk = 0;
		int32_t column = -1;
		stock::list < int32_t > rows;

	};

	struct snapshot_diff {

		stock::list < diff_entry > entries;
		bool entities_changed = false;
		bool resources_changed = false;

	};

	struct snapshot_ring {

		stock::list < snapshot > slots;
		int32_t capacity = 0;
		int32_t next = 0;
		int32_t held = 0;

	};

	void snapshot_take ( const world& from, snapshot& out );

	int64_t snapshot_bytes ( const snapshot& of );

	bool snapshot_restore ( world& into, const snapshot& from );

	uint64_t snapshot_hash ( const world& of );

	uint64_t snapshot_hash_rows ( const world& of, const table& rows, int32_t chunk, int32_t column, uint64_t hash );

	uint64_t snapshot_hash_cells ( const type_record& record, const uint8_t* cells, int32_t count, uint64_t hash );

	bool snapshot_same_cell ( const type_record& record, const uint8_t* a, const uint8_t* b );

	void snapshot_compare ( const world& in, const snapshot& before, const snapshot& after, snapshot_diff& out );

	void ring_start ( snapshot_ring& ring, int32_t capacity );

	void ring_push ( snapshot_ring& ring, const world& from );

	const snapshot* ring_back ( const snapshot_ring& ring, int32_t ticks );

}