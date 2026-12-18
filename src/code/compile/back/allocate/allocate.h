#pragma once

#include "code/compile/back/machine/machine.h"
#include "stock/strings/writer/writer.h"

#define ALLOCATE_MOST_OPERANDS 48

namespace code {

	struct allocate_interval {

		int32_t vreg = -1;
		int32_t start = 0x7FFFFFFF;
		int32_t end = -1;
		int32_t reg = -1;
		int32_t spill = -1;
		bool is_float = false;

	};

	struct allocate_segment {

		int32_t start = 0;
		int32_t end = 0;

	};

	struct allocate_access {

		int32_t reads [ ALLOCATE_MOST_OPERANDS ];
		int32_t writes [ ALLOCATE_MOST_OPERANDS ];
		int32_t read_count = 0;
		int32_t write_count = 0;

	};

	struct allocate_state {

		machine_function* into = nullptr;
		stock::list < int32_t > block_start;
		stock::list < int32_t > block_end;
		stock::list < allocate_interval > intervals;
		stock::list < stock::list < allocate_segment > > fixed;
		stock::list < uint64_t > live_in;
		stock::list < uint64_t > live_out;
		int32_t words = 0;

	};

	bool allocate_function ( machine_function& into, stock::writer& why );

	void allocate_access_of ( const machine_instruction& one, allocate_access& out );

	void allocate_add_read ( allocate_access& out, int32_t reg );

	void allocate_add_write ( allocate_access& out, int32_t reg );

	void allocate_successors ( const machine_function& from, int32_t block, stock::list < int32_t >& out );

	void allocate_liveness ( allocate_state& s );

	void allocate_intervals ( allocate_state& s );

	void allocate_fixed ( allocate_state& s );

	bool allocate_conflicts ( const allocate_state& s, int32_t reg, int32_t start, int32_t end );

	bool allocate_scan ( allocate_state& s, stock::writer& why );

	bool allocate_rewrite ( allocate_state& s, stock::writer& why );

	bool allocate_map ( allocate_state& s, machine_operand& operand, bool read, bool write, int32_t& next_integer, int32_t& next_float, stock::list < machine_instruction >& before, stock::list < machine_instruction >& after, stock::writer& why );

}