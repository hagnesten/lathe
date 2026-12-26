#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool atomic_values_are ( const translation& t, int32_t type );

	ir_type atomic_values_width ( translation& t, int32_t type, int32_t place );

	int32_t atomic_values_bits ( translation& t, ir_type width, const operand& value );

	bool atomic_values_outside ( translation& t, int32_t type );

	operand atomic_values_place ( translation& t, int32_t type, int32_t address );

	operand atomic_values_called ( translation& t, const char* name, int32_t type, const int32_t* addresses, int32_t count, int32_t place );

	int32_t atomic_values_read ( translation& t, int32_t type, int32_t address, int32_t place );

	operand atomic_values_change_outside ( translation& t, uint32_t mark, const operand& target, const operand& right, bool before, int32_t place );

	operand atomic_values_assign ( translation& t, const operand& target, const operand& given, int32_t place );

	operand atomic_values_change ( translation& t, uint32_t mark, const operand& target, const operand& given, bool before, int32_t place );

}