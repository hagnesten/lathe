#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/middle/evaluate/evaluate.h"

#define CONSTANTS_ATOM_LEVEL 5

namespace code {

	struct constant_trial {

		int32_t function = -1;
		int32_t address = -1;
		int32_t previous = -1;
		int32_t current = -1;
		bool discard = false;

	};

	bool constants_prepare ( void* context, int32_t symbol );

	bool constants_scalar ( translation& t, int32_t type );

	bool constants_call ( translation& t, int32_t function_index, const stock::list < operand >& arguments, int32_t place, operand& out );

	void constants_open ( translation& t, int32_t place, constant_trial& out );

	bool constants_close ( translation& t, const constant_trial& given, int32_t symbol, ir_symbol& out );

	bool constants_keep ( evaluate_state& from, int32_t region, ir_symbol& out );

	void constants_condition ( translation& t, int32_t start, bool commas, int32_t& known );

	bool constants_value ( translation& t, int32_t start, bool atom, operand& out );

	bool constants_global ( translation& t, int32_t symbol, int32_t type, int32_t start, int32_t place );

}