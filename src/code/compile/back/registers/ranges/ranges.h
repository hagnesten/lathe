#pragma once

#include "code/compile/back/registers/accesses/accesses.h"
#include "code/compile/middle/graph/graph.h"

#define RANGES_DEEPEST 6
#define RANGES_PER_LOOP 8.0
#define RANGES_LANDING 0.01

namespace code {

	enum class register_part : uint8_t {

		WHOLE,
		LOOP,
		BLOCK,
		USE

	};

	struct register_traits {

		register_part part = register_part::WHOLE;
		int32_t loop = -1;
		int32_t slot = -1;
		bool kept = false;

	};

	struct register_spot {

		int32_t block = 0;
		int32_t value = 0;

	};

	struct register_span {

		int32_t start = 0;
		int32_t end = 0;
		int32_t next = -1;

	};

	struct register_wish {

		int32_t value = -1;
		int32_t hint = -1;
		double hint_heat = 0.0;
		double heat = 0.0;
		double weight = 0.0;

	};

	struct register_state {

		machine_function* into = nullptr;
		bool brief = false;
		flow_graph graph;
		flow_loops loops;
		stock::list < double > heat;
		stock::list < int32_t > block_start;
		stock::list < int32_t > block_end;
		stock::list < int32_t > crossing;
		int32_t words = 0;
		stock::list < uint64_t > entering;
		stock::list < uint64_t > leaving;
		stock::list < register_span > spans;
		stock::list < int32_t > first_span;
		stock::list < register_wish > wishes;
		stock::list < int32_t > owners;
		stock::list < uint64_t > taken;
		int32_t stretch = 0;
		stock::list < register_traits > traits;
		stock::list < int32_t > places;
		stock::list < int32_t > failed;

	};

	void ranges_graph ( register_state& s );

	void ranges_heat ( register_state& s );

	void ranges_crossing ( register_state& s );

	void ranges_flow ( register_state& s, const stock::list < uint64_t >& defined );

	void ranges_trace ( register_state& s );

	void ranges_add ( register_state& s, int32_t reg, int32_t start, int32_t end );

	void ranges_weigh ( register_state& s, const machine_instruction& one, const register_accesses& access, double heat );

	void ranges_hint ( register_wish& wish, int32_t hint, double heat );

	bool ranges_live ( const register_state& s, const stock::list < uint64_t >& bits, int32_t block, int32_t value );

	void ranges_mark ( uint64_t* bits, int32_t start, int32_t end );

	bool ranges_marked ( const uint64_t* bits, int32_t start, int32_t end );

}