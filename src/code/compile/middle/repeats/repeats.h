#pragma once

#include "code/compile/middle/ir/ir.h"
#include "code/compile/middle/ssa/ssa.h"

#define REPEATS_MOST_HELD 64

namespace code {

	struct repeats_place {

		int32_t base = -1;
		int64_t offset = 0;
		int64_t size = 0;

	};

	struct repeats_held {

		repeats_place place;
		ir_type type = ir_type::NONE;
		int32_t value = -1;

	};

	struct repeats_state {

		ir_function* into = nullptr;
		ssa_graph graph;
		stock::list < uint8_t > open;
		stock::list < int32_t > heads;
		stock::list < int32_t > next;
		stock::list < int32_t > entered;
		stock::list < stock::list < repeats_held > > held;
		stock::list < int32_t > forward;
		stock::list < uint8_t > removed;
		bool changed = false;

	};

	bool repeats_remove ( ir_function& into );

	void repeats_addresses ( ir_function& into );

	void repeats_constants ( repeats_state& s );

	void repeats_open ( repeats_state& s );

	repeats_place repeats_place_of ( const ir_function& from, int32_t address, int64_t size );

	bool repeats_meet ( const repeats_state& s, const repeats_place& a, const repeats_place& b );

	void repeats_forget ( const repeats_state& s, stock::list < repeats_held >& held, const repeats_place& written );

	bool repeats_is_pure ( const ir_instruction& one );

	int32_t repeats_slot ( const repeats_state& s, const ir_instruction& one );

	int32_t repeats_enter ( repeats_state& s, int32_t value );

	void repeats_replace ( repeats_state& s, int32_t value, int32_t by );

	void repeats_block ( repeats_state& s, int32_t block );

	void repeats_memory ( repeats_state& s, stock::list < repeats_held >& held, int32_t value );

}