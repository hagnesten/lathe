#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sim/voxels/chunks/chunks.h"

#define PARTING_LEFT 1u
#define PARTING_RIGHT 2u
#define PARTING_BOTTOM 4u
#define PARTING_TOP 8u
#define PARTING_BACK 16u
#define PARTING_FRONT 32u
#define PARTING_ROUND 63u
#define PARTING_EVERY -1

namespace sim {

	struct part_run {

		int32_t slot = 0;
		int32_t row = PARTING_EVERY;
		uint32_t mask = 0;
		int32_t root = 0;

	};

	struct part_piece {

		int32_t root = 0;
		int32_t count = 0;
		bool held = false;
		chunk_place low;
		chunk_place high;

	};

	struct part_span {

		int32_t from = 0;
		int32_t to = 0;

	};

	struct part_work {

		stock::list < part_run > runs;
		stock::list < int32_t > firsts;
		stock::list < int32_t > rows;
		stock::list < part_piece > pieces;

	};

	int32_t parting_root ( part_work& of, int32_t run );

	void parting_join ( part_work& of, int32_t a, int32_t b );

	void parting_gather ( const chunk_grid& of, int32_t slot, part_work& out );

	part_span parting_row ( const part_work& of, int32_t slot, int32_t row );

	void parting_touch ( part_work& of, int32_t slot, int32_t row, int32_t other, int32_t other_row );

	void parting_beside ( part_work& of, int32_t slot, int32_t row, int32_t other );

	uint32_t parting_hold ( const chunk_grid& of, int32_t slot, int32_t row, uint32_t mask );

	void parting_find ( const chunk_grid& of, uint32_t hold, part_work& out );

	bool parting_take ( chunk_grid& of, part_work& work, const part_piece& piece, stock::list < uint8_t >& made, chunk_place& corner );

	void parting_drop ( chunk_grid& of, part_work& work, const part_piece& piece );

}