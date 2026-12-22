#pragma once

#include "code/compile/front/initialize/initialize.h"

namespace code {

	int32_t comparisons_defaulted_record ( translation& t, int32_t function_index );

	operand comparisons_default_equal ( translation& t, int32_t record_index, int32_t left, int32_t right, int32_t place );

	bool comparisons_part ( translation& t, const object_part& part, int32_t left, int32_t right, int32_t place, int32_t& value, int32_t& known );

}