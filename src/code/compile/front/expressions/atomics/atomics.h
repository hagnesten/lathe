#pragma once

#include "code/compile/front/supplied/supplied.h"
#include "code/compile/front/unit/unit.h"

namespace code {

	operand expressions_atomic ( translation& t, const supplied_function& called, int32_t place );

	int32_t expressions_atomic_load ( translation& t, ir_type width, int32_t address );

	int32_t expressions_atomic_changed ( translation& t, ir_op op, ir_type width, int32_t before, int32_t given );

	int32_t expressions_atomic_change ( translation& t, ir_op op, ir_type width, int32_t address, int32_t given );

	int32_t expressions_atomic_compare ( translation& t, ir_type width, int32_t address, int32_t expected, int32_t wanted );

	bool expressions_atomic_order ( translation& t, bool& strict );

}