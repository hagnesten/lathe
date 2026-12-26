#pragma once

#include "code/compile/middle/ir/ir.h"

#define WIDE_DIVIDE "(divide 128 bits)"

namespace code {

	struct wide_pair {

		int32_t low = -1;
		int32_t high = -1;

	};

	struct wide_state {

		ir_function* into = nullptr;
		int32_t divide = -1;
		int32_t after = -1;
		stock::list < wide_pair > pairs;
		stock::list < int32_t > phis;
		stock::list < int32_t > calls;

	};

	void wide_split ( ir_module& module, int32_t function_index );

	int32_t wide_make_divide ( ir_module& module );

	void wide_instruction ( wide_state& s, int32_t value );

	wide_pair wide_of ( wide_state& s, int32_t value );

	int32_t wide_add ( wide_state& s, ir_op op, int32_t a, int32_t b );

	int32_t wide_test ( wide_state& s, ir_op op, int32_t a, int32_t b );

	int32_t wide_number ( wide_state& s, int64_t number );

	wide_pair wide_load ( wide_state& s, int32_t address );

	void wide_store ( wide_state& s, int32_t address, const wide_pair& value );

	wide_pair wide_plus ( wide_state& s, const wide_pair& a, const wide_pair& b );

	wide_pair wide_minus ( wide_state& s, const wide_pair& a, const wide_pair& b );

	wide_pair wide_times ( wide_state& s, const wide_pair& a, const wide_pair& b );

	wide_pair wide_each ( wide_state& s, ir_op op, const wide_pair& a, const wide_pair& b );

	wide_pair wide_choose ( wide_state& s, int32_t condition, const wide_pair& yes, const wide_pair& no );

	wide_pair wide_negate_if ( wide_state& s, const wide_pair& a, int32_t mask );

	wide_pair wide_shift ( wide_state& s, ir_op op, const wide_pair& a, int32_t count );

	wide_pair wide_quotient ( wide_state& s, ir_op op, const wide_pair& a, const wide_pair& b );

	int32_t wide_less ( wide_state& s, bool is_signed, const wide_pair& a, const wide_pair& b );

	void wide_compare ( wide_state& s, int32_t value );

	void wide_to_float ( wide_state& s, int32_t value );

	int32_t wide_power ( ir_function& into, ir_type type, int32_t exponent );

	wide_pair wide_from_float ( wide_state& s, const ir_instruction& one );

	void wide_call ( wide_state& s, int32_t value );

}