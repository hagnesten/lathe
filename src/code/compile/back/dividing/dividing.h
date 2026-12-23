#pragma once

#include "code/compile/back/select/select.h"

namespace code {

	bool dividing_run ( select_state& s, const ir_instruction& one, int32_t made );

	int64_t dividing_factor ( int64_t divisor, int32_t power );

	int32_t dividing_apply ( select_state& s, machine_op op, uint8_t width, int32_t left, const machine_operand& right );

	int32_t dividing_high ( select_state& s, machine_op op, int32_t value, int64_t factor );

	int32_t dividing_bias ( select_state& s, uint8_t width, int32_t value, int32_t shift );

	int32_t dividing_quotient ( select_state& s, const ir_instruction& one, uint8_t width, int32_t value, int64_t divisor );

}