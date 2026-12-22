#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	operand expressions_member ( translation& t, const operand& object, bool arrow, int32_t place );

	operand expressions_scalar_destructor ( translation& t, int32_t type, int32_t place );

	operand expressions_field ( translation& t, const operand& object, int32_t field_index, int32_t place );

	operand expressions_index ( translation& t, const operand& base, const operand& index, int32_t place );

	operand expressions_dereference ( translation& t, const operand& pointer, int32_t place );

	operand expressions_address_of ( translation& t, const operand& target, int32_t place );

	operand expressions_overloaded ( translation& t, uint32_t mark, const operand* operands, int32_t count, int32_t place, bool& found );

}