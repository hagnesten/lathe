#pragma once

#include "code/compile/middle/ir/ir.h"

#define EVALUATE_MOST_STEPS 50000000ll
#define EVALUATE_MOST_DEPTH 400
#define EVALUATE_MOST_BYTES 67108864ll
#define EVALUATE_LONG_PAIR 32

namespace code {

	typedef bool ( *evaluate_prepare ) ( void* context, int32_t symbol );

	struct evaluate_value {

		int64_t bits = 0;
		int64_t high = 0;
		int32_t region = -1;
		int32_t function = -1;
		int32_t high_region = -1;
		int32_t high_function = -1;

	};

	struct evaluate_region {

		stock::list < uint8_t > bytes;
		stock::list < int64_t > tag_offsets;
		stock::list < int32_t > tag_regions;
		bool readable = true;
		bool writable = true;
		bool freed = false;
		ir_memory taken = ir_memory::NONE;

	};

	struct evaluate_state {

		ir_module* module = nullptr;
		evaluate_prepare prepare = nullptr;
		void* context = nullptr;
		stock::list < evaluate_region > regions;
		stock::list < int32_t > symbol_regions;
		int64_t steps = 0;
		int64_t bytes = 0;
		int32_t depth = 0;
		int32_t handed = -1;
		stock::list < evaluate_value > returned;
		bool asked = false;
		stock::writer why;

	};

	bool evaluate_memory ( evaluate_state& s, ir_memory role, const evaluate_value* arguments, evaluate_value& result );

	bool evaluate_settled ( evaluate_state& s );

	bool evaluate_call ( evaluate_state& s, int32_t symbol, const evaluate_value* arguments, int32_t count, evaluate_value& result );

	void evaluate_release ( evaluate_state& s, const ir_function& from, const stock::list < evaluate_value >& values );

	int32_t evaluate_outgoing ( evaluate_state& s, const ir_function& from );

	bool evaluate_function ( evaluate_state& s, int32_t function_index, const evaluate_value* arguments, int32_t count, evaluate_value& result );

	int32_t evaluate_region_add ( evaluate_state& s, int64_t size, bool writable );

	bool evaluate_symbol ( evaluate_state& s, int32_t symbol, evaluate_value& out );

	bool evaluate_load ( evaluate_state& s, const evaluate_value& address, ir_type type, evaluate_value& out );

	bool evaluate_store ( evaluate_state& s, const evaluate_value& address, ir_type type, const evaluate_value& value );

	void evaluate_leave ( evaluate_state& s, const evaluate_value& from, int64_t size );

	bool evaluate_arrive ( evaluate_state& s, const evaluate_value& to, int64_t size );

	bool evaluate_copy ( evaluate_state& s, const evaluate_value& to, const evaluate_value& from, int64_t size, bool zero );

	bool evaluate_reach ( evaluate_state& s, const evaluate_value& address, int64_t size, bool writing );

	bool evaluate_arithmetic ( evaluate_state& s, const ir_instruction& one, ir_type operand, const evaluate_value& a, const evaluate_value& b, evaluate_value& out );

	bool evaluate_long ( evaluate_state& s, const ir_instruction& one, ir_type operand, const evaluate_value& a, const evaluate_value& b, evaluate_value& out );

	bool evaluate_convert ( evaluate_state& s, const ir_instruction& one, ir_type operand, const evaluate_value& a, evaluate_value& out );

	bool evaluate_fail ( evaluate_state& s, const char* message );

	bool evaluate_step ( evaluate_state& s );

}