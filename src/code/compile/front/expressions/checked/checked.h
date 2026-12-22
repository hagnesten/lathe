#pragma once

#include "code/compile/front/supplied/supplied.h"
#include "code/compile/front/unit/unit.h"

namespace code {

	operand expressions_checked ( translation& t, const supplied_function& called, int32_t place );

	int32_t expressions_checked_high ( translation& t, ir_op op, const int32_t* values, const bool* is_signed, int32_t low );

}