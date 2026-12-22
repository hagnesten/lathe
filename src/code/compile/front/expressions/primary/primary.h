#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/qualify/qualify.h"

namespace code {

	operand expressions_postfix ( translation& t, operand base );

	operand expressions_primary ( translation& t );

	operand expressions_resolved ( translation& t, resolved& found );

	operand expressions_variable ( translation& t, int32_t index, int32_t place );

	operand expressions_variable_place ( translation& t, int32_t index, int32_t place );

	bool expressions_current_this ( translation& t, int32_t place, int32_t& value, int32_t& type );

	operand expressions_this ( translation& t, int32_t place );

}