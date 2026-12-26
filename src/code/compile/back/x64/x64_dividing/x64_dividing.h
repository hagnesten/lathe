#pragma once

#include "code/compile/back/x64/x64_select/x64_select.h"

namespace code {

	bool x64_dividing_run ( select_state& s, const ir_instruction& one, int32_t made );

	int64_t x64_dividing_factor ( int64_t divisor, int32_t power );

	int32_t x64_dividing_apply ( select_state& s, machine_op op, uint8_t width, int32_t left, const machine_operand& right );

	int32_t x64_dividing_high ( select_state& s, machine_op op, int32_t value, int64_t factor );

	int32_t x64_dividing_bias ( select_state& s, uint8_t width, int32_t value, int32_t shift );

	int32_t x64_dividing_quotient ( select_state& s, const ir_instruction& one, uint8_t width, int32_t value, int64_t divisor );

}