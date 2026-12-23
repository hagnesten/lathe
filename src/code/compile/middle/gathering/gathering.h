#pragma once

#include "code/compile/middle/repeats/repeats.h"

#define GATHERING_LEAST_CLEARED 16

namespace code {

	struct gathering_write {

		int64_t offset = 0;
		int64_t size = 0;
		uint64_t bits = 0;
		int32_t store = -1;

	};

	struct gathering_state {

		ir_function* into = nullptr;
		repeats_state memory;
		stock::list < gathering_write > writes;
		int32_t base = -1;

	};

	void gathering_run ( ir_function& into );

	void gathering_block ( gathering_state& s, int32_t block );

	bool gathering_writes_constant ( const ir_function& from, const ir_instruction& one );

	bool gathering_meets ( const gathering_state& s, const ir_instruction& one );

	void gathering_add ( gathering_state& s, int32_t store );

	void gathering_flush ( gathering_state& s );

	int32_t gathering_zeros ( const gathering_state& s, int32_t first );

	int32_t gathering_join ( gathering_state& s, int32_t first, int64_t size );

}