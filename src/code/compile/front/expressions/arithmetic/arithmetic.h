#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	operand expressions_arithmetic ( translation& t, uint32_t mark, const operand& left, const operand& right, int32_t place );

	void expressions_same_record ( translation& t, operand& left, operand& right, int32_t place );

	operand expressions_compare ( translation& t, uint32_t mark, const operand& left, const operand& right, int32_t place );

	operand expressions_logical ( translation& t, bool is_and, const operand& left, int32_t least, int32_t place );

	int64_t expressions_fold ( translation& t, ir_op op, int64_t a, int64_t b, int32_t type, int32_t place );

	double expressions_fold_real ( ir_op op, double a, double b, bool single );

}