#pragma once

#include "code/compile/front/unit/unit.h"

#define REST_INTEGERS 0
#define REST_FLOATS 4
#define REST_STACKED 8
#define REST_SAVED 16
#define REST_LIST 24
#define REST_FLOAT_STEP 16

namespace code {

	int32_t expressions_rest_list ( translation& t, int32_t place );

	operand expressions_rest_start ( translation& t, int32_t place );

	int32_t expressions_rest_taken ( translation& t, int32_t list, const passed_shape& shape );

	int32_t expressions_rest_stacked ( translation& t, int32_t list, const passed_shape& shape );

	int32_t expressions_rest_here ( translation& t, int32_t list, const passed_shape& shape );

	operand expressions_rest_next ( translation& t, int32_t place );

	operand expressions_rest_copy ( translation& t, int32_t place );

}