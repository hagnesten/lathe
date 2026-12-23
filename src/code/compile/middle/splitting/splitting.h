#pragma once

#include "code/compile/middle/ir/ir.h"

#define SPLITTING_MOST_SIZE 256
#define SPLITTING_MOST_PIECES 32
#define SPLITTING_MOST_CARRIED 32

namespace code {

	struct splitting_piece {

		int64_t start = 0;
		int64_t end = 0;
		ir_type type = ir_type::NONE;
		int32_t slot = -1;

	};

	struct splitting_slot {

		bool fine = false;
		bool copied = false;
		bool mixed = false;
		stock::list < splitting_piece > pieces;
		stock::list < int64_t > edges;

	};

	struct splitting_state {

		ir_function* into = nullptr;
		stock::list < int32_t > root;
		stock::list < int64_t > offset;
		stock::list < int32_t > slot_of;
		stock::list < splitting_slot > slots;
		stock::list < int32_t > blocks;

	};

	bool splitting_run ( ir_function& into );

	void splitting_trace ( splitting_state& s );

	void splitting_check ( splitting_state& s );

	void splitting_refuse ( splitting_state& s, int32_t value );

	int32_t splitting_find ( const splitting_state& s, int32_t value );

	bool splitting_cover ( splitting_slot& slot, int64_t start, int64_t end, ir_type type );

	bool splitting_edge ( splitting_slot& slot, int64_t at );

	void splitting_reach ( splitting_state& s, int32_t address, int64_t size );

	bool splitting_loosen ( splitting_state& s, int32_t address, int64_t size );

	bool splitting_mirror ( splitting_state& s, int32_t from, int64_t from_offset, int32_t to, int64_t to_offset, int64_t size );

	void splitting_spread ( splitting_state& s );

	void splitting_fill ( splitting_slot& slot, int64_t size );

	const splitting_piece& splitting_piece_at ( const splitting_slot& slot, int64_t offset );

	void splitting_rewrite ( splitting_state& s, int32_t value );

	void splitting_access ( splitting_state& s, int32_t value );

	void splitting_block ( splitting_state& s, int32_t value );

}