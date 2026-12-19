#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool comparisons_is_defaulted_equal ( translation& t, int32_t function_index );

	operand comparisons_default_equal ( translation& t, int32_t record_index, int32_t left, int32_t right, int32_t place );

	bool comparisons_part ( translation& t, int32_t type, int32_t left, int32_t right, int32_t place, int32_t& value, int32_t& known );

	operand comparisons_rewritten ( translation& t, uint32_t mark, const operand* operands, int32_t place, bool& found );

}