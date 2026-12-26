#pragma once

#include "code/compile/back/arm64/arm_select/arm_select.h"

namespace code {

	void arm_dividing_run ( select_state& s, const ir_instruction& one, int32_t made );

	int64_t arm_dividing_factor ( int64_t divisor, int32_t power );

	uint32_t arm_dividing_moved ( uint32_t word, uint8_t width, uint32_t kind, int32_t amount );

	int32_t arm_dividing_power ( select_state& s, bool is_signed, uint8_t width, int32_t value, int32_t shift );

	int32_t arm_dividing_quotient ( select_state& s, bool is_signed, uint8_t width, int32_t value, int64_t divisor );

	bool arm_dividing_known ( select_state& s, const ir_instruction& one, uint8_t width, int32_t made );

}