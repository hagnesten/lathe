#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/threading/atomic/atomic.h"
#include "world/types/types.h"
#include "world/entities/entities.h"

#define TABLE_CHUNK_BYTES 16384
#define TABLE_NO_COLUMN -1

namespace world {

	struct table_column {

		int32_t type = TYPES_NONE;
		int32_t offset = 0;
		int32_t size = 0;

	};

	struct table_chunk {

		void* block = nullptr;
		uint8_t* memory = nullptr;
		int32_t rows = 0;
		uint64_t serial = 0;
		stock::list < uint64_t > written;
		stock::list < uint32_t > edits;
		stock::list < uint64_t > touched;

	};

	extern stock::atomic < uint64_t > table_serial;

	struct table {

		stock::list < int32_t > types;
		uint64_t signature = 0;
		stock::list < table_column > columns;
		int32_t capacity = 0;
		int32_t chunk_bytes = 0;
		stock::list < table_chunk > chunks;
		int32_t rows = 0;
		uint64_t moved = 0;

	};

	uint64_t table_signature ( const int32_t* types, int32_t count );

	bool table_layout ( const type_registry& registry, table& out, int32_t capacity );

	bool table_make ( const type_registry& registry, const int32_t* types, int32_t count, table& out );

	int32_t table_column_of ( const table& of, int32_t type );

	int32_t table_chunk_make ( table& into, uint64_t tick );

	void table_mark ( table_chunk& place, int32_t column, uint64_t tick );

	bool table_push ( const type_registry& registry, table& into, entity which, uint64_t tick, int32_t& chunk, int32_t& row );

	entity table_remove ( table& from, uint64_t tick, int32_t chunk, int32_t row );

	uint8_t* table_cell ( table& of, int32_t chunk, int32_t row, int32_t column );

	const uint8_t* table_cell ( const table& of, int32_t chunk, int32_t row, int32_t column );

	entity* table_entities ( table& of, int32_t chunk );

	const entity* table_entities ( const table& of, int32_t chunk );

	void table_release ( table& of );

}