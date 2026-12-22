#pragma once

#include "code/compile/middle/ssa/ssa.h"

#define SUSPEND_ORIGIN 16

namespace code {

	struct suspend_state {

		int32_t frame = -1;
		int32_t index = -1;
		int64_t size = 0;
		int32_t align = SUSPEND_ORIGIN;
		ssa_graph graph;
		stock::list < int64_t > kept;
		stock::list < int32_t > fetched;
		stock::list < int32_t > touched;
		stock::list < int32_t > code;

	};

	struct suspend_access {

		stock::list < int32_t > read;
		stock::list < int32_t > written;

	};

	int64_t suspend_place ( suspend_state& state, int64_t size, int32_t align );

	int32_t suspend_dispatch ( ir_function& into, int32_t index, const stock::list < int32_t >& starts, int32_t first, int32_t count );

	void suspend_waiting ( const ir_function& from, const stock::list < int32_t >& resumes, stock::list < uint8_t >& out );

	void suspend_slots ( ir_function& into, const stock::list < int32_t >& resumes, suspend_state& state );

	void suspend_homes ( ir_function& into, stock::list < int32_t >& code );

	bool suspend_near ( const ir_function& from, int32_t value );

	bool suspend_lost ( const ir_function& from, const suspend_state& state, int32_t value, int32_t block );

	void suspend_note ( const ir_function& from, suspend_state& state, int32_t value, int32_t block );

	void suspend_find ( ir_function& into, suspend_state& state );

	int32_t suspend_push ( ir_function& into, suspend_state& state, int32_t block, ir_op op, ir_type type, int32_t a, int32_t b );

	int32_t suspend_address ( ir_function& into, suspend_state& state, int32_t block, int64_t offset );

	int32_t suspend_fetch ( ir_function& into, suspend_state& state, int32_t value, int32_t block );

	void suspend_keep ( ir_function& into, suspend_state& state, int32_t value, int32_t block );

	void suspend_leave ( ir_function& into, suspend_state& state, int32_t block );

	void suspend_rewrite ( ir_function& into, suspend_state& state, int32_t block );

	void suspend_split ( ir_function& into, const stock::list < int32_t >& resumes, suspend_state& state );

}