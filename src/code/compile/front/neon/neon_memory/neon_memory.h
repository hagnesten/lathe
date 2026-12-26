#pragma once

#include "code/compile/front/neon/neon_calls/neon_calls.h"

#define NEON_MEMORY_FIRST ( ARM_V0 + 16 )
#define NEON_MEMORY_INDEX ( ARM_V0 + 20 )
#define NEON_MEMORY_KEPT ( ARM_V0 + 21 )
#define NEON_MEMORY_ADDRESS ARM_X8

namespace code {

	enum class neon_reach : uint8_t {

		WHOLE,
		LANE,
		SPREAD,
		APART

	};

	struct neon_memory_call {

		neon_match found;
		neon_reach reach = neon_reach::WHOLE;
		int32_t count = 1;
		bool stores = false;

	};

	bool neon_memory_named ( const stock::text& name, neon_memory_call& out );

	int32_t neon_group ( translation& t, const neon_value& one, int32_t count, int32_t place );

	int32_t neon_step ( translation& t, const char* text, const neon_value& made, const neon_value& a, const neon_value& b, const neon_value& c, int32_t place );

	int32_t neon_put ( translation& t, const neon_value& one, int64_t lane, int32_t scalar, int32_t place );

	void neon_store_lane ( translation& t, const neon_value& one, int64_t lane, int32_t address, int32_t place );

	void neon_list ( translation& t, const stock::text& text, ir_listing&& listing, const stock::list < int32_t >& values, int32_t place );

	void neon_interleave ( translation& t, const neon_memory_call& call, const neon_value& shape, int32_t pointer, int32_t group, int32_t place );

	operand neon_move ( translation& t, const neon_memory_call& call, const stock::text& name, const stock::list < operand >& given, int32_t place );

	int32_t neon_table ( translation& t, const stock::list < int32_t >& tables, int32_t index, int32_t kept, int32_t bytes, int32_t place );

	operand neon_tables ( translation& t, const stock::text& name, const stock::list < operand >& given, int32_t place );

	operand neon_pairs ( translation& t, const char* first, const char* second, const neon_match& found, const stock::list < operand >& given, int32_t place );

	operand neon_poly ( translation& t, bool high, const stock::list < operand >& given, int32_t place );

	operand neon_memory ( translation& t, const stock::text& name, const stock::list < operand >& given, int32_t place );

}