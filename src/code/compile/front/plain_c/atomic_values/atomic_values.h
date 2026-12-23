#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool atomic_values_are ( const translation& t, int32_t type );

	ir_type atomic_values_width ( translation& t, int32_t type, int32_t place );

	int32_t atomic_values_bits ( translation& t, ir_type width, const operand& value );

	operand atomic_values_assign ( translation& t, const operand& target, const operand& given, int32_t place );

	operand atomic_values_change ( translation& t, uint32_t mark, const operand& target, const operand& given, bool before, int32_t place );

}