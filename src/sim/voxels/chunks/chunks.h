#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define CHUNKS_SIDE 16
#define CHUNKS_ROWS 256
#define CHUNKS_CELLS 4096
#define CHUNKS_ROW_FULL 0xFFFFu
#define CHUNKS_MOST 64
#define CHUNKS_STORED 256u
#define CHUNKS_NONE -1
#define CHUNKS_RUNS_HEAD 12

namespace sim {

	struct chunk_place {

		int32_t x = 0;
		int32_t y = 0;
		int32_t z = 0;

	};

	struct chunk_head {

		int32_t across = 0;
		int32_t up = 0;
		int32_t deep = 0;
		int32_t room = 0;
		int32_t used = 0;
		int32_t free = CHUNKS_NONE;
		int32_t solid = 0;
		uint32_t spare = 0;
		uint64_t mark = 0;

	};

	struct chunk {

		uint16_t rows [ CHUNKS_ROWS ] = { };
		uint8_t kinds [ CHUNKS_CELLS ] = { };
		int32_t solid = 0;
		int32_t next = CHUNKS_NONE;

	};

	struct chunk_grid {

		chunk_head* head = nullptr;
		uint32_t* table = nullptr;
		chunk* chunks = nullptr;

	};

	int64_t chunks_bytes ( int32_t across, int32_t up, int32_t deep, int32_t room );

	bool chunks_fits ( int32_t across, int32_t up, int32_t deep );

	bool chunks_clear ( stock::list < uint8_t >& bytes, int32_t across, int32_t up, int32_t deep, int32_t room );

	bool chunks_open ( uint8_t* bytes, int64_t size, chunk_grid& out );

	bool chunks_grow ( stock::list < uint8_t >& bytes, int32_t more );

	int32_t chunks_count ( const chunk_grid& of );

	int32_t chunks_left ( const chunk_grid& of );

	int32_t chunks_slot ( const chunk_grid& of, int32_t x, int32_t y, int32_t z );

	bool chunks_inside ( const chunk_grid& of, int32_t x, int32_t y, int32_t z );

	int32_t chunks_need ( const chunk_grid& of, chunk_place low, chunk_place high );

	const chunk* chunks_stored ( const chunk_grid& of, int32_t slot );

	uint32_t chunks_kind ( const chunk_grid& of, int32_t x, int32_t y, int32_t z );

	uint32_t chunks_row ( const chunk_grid& of, int32_t slot, int32_t row );

	int32_t chunks_solid ( const chunk_grid& of, int32_t slot );

	chunk* chunks_unpack ( chunk_grid& of, int32_t slot );

	void chunks_put ( chunk_grid& of, chunk& into, int32_t cell, uint32_t kind );

	void chunks_settle ( chunk_grid& of, int32_t slot );

	bool chunks_set ( chunk_grid& of, int32_t x, int32_t y, int32_t z, uint32_t kind );

	void chunks_mark ( chunk_grid& of, const int32_t* slots, int32_t count );

	uint64_t chunks_hash ( const chunk_grid& of );

	void chunks_tally ( const chunk_grid& of, int32_t* out );

	void chunks_run ( uint32_t kind, uint32_t count, stock::list < uint8_t >& out );

	bool chunks_replace ( chunk_grid& of, int32_t slot, const uint8_t* kinds );

	void chunks_pack ( const chunk_grid& of, int32_t slot, stock::list < uint8_t >& out );

	bool chunks_unwrap ( const uint8_t* from, int32_t size, uint8_t* kinds );

	void chunks_write ( const chunk_grid& of, stock::list < uint8_t >& out );

	bool chunks_read ( const uint8_t* from, int32_t size, stock::list < uint8_t >& bytes );

}