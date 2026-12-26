#pragma once

#include "code/compile/front/unit/unit.h"

#define ARM_PASSING_INTEGERS 8
#define ARM_PASSING_FLOATS 8
#define ARM_PASSING_MOST_ALIKE 4
#define ARM_REST_STACKED 0
#define ARM_REST_INTEGERS_END 8
#define ARM_REST_FLOATS_END 16
#define ARM_REST_INTEGERS 24
#define ARM_REST_FLOATS 28
#define ARM_REST_LIST 32
#define ARM_REST_SAVED_INTEGERS 64
#define ARM_REST_SAVED_FLOATS 128

namespace code {

	bool arm_passing_alike ( translation& t, int32_t type, ir_type& base, bool& lanes, int32_t& count );

	int32_t arm_passing_natural_align ( translation& t, int32_t type );

	passed_shape arm_passing_shape ( translation& t, int32_t type );

	passed_shape arm_passing_open ( const passed_shape& given );

	passed_shape arm_passing_open_value ( translation& t, const passed_shape& given, int32_t& value );

	bool arm_passing_permitted ( translation& t, int32_t type );

	int32_t arm_passing_rest_next ( translation& t, int32_t list, const passed_shape& shape );

	uint16_t arm_passing_result_flags ( const passed_shape& shape );

	passed_place arm_passing_place ( passing_state& state, const passed_shape& shape );

	void arm_passing_rest_start ( translation& t, int32_t list, int32_t saved );

	int32_t arm_passing_rest_here ( translation& t, int32_t list, const passed_shape& shape );

	int32_t arm_passing_rest_taken ( translation& t, int32_t from, const passed_shape& shape );

}