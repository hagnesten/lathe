#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	operand expressions_unary ( translation& t );

	operand expressions_assign_record ( translation& t, const operand& left, const operand& right, int32_t place );

	operand expressions_assign ( translation& t, uint32_t mark, const operand& left, const operand& right, int32_t place );

	operand expressions_increment ( translation& t, const operand& target, bool up, bool post, int32_t place );

	operand expressions_unary_operation ( translation& t, uint32_t mark, const operand& value, int32_t place );

	operand expressions_converted ( translation& t, const operand& value, int32_t place );

	bool expressions_store ( translation& t, int32_t address, int32_t type, const bit_span& bits, const operand& value, int32_t place );

}