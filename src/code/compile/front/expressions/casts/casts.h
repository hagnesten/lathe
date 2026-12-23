#pragma once

#include "code/compile/front/unit/unit.h"

#define EXPRESSIONS_STATIC 0
#define EXPRESSIONS_REINTERPRET 1
#define EXPRESSIONS_CONST 2
#define EXPRESSIONS_STYLE_C 3

namespace code {

	operand expressions_cast ( translation& t, int32_t type, const operand& value, int32_t place, int32_t how );

	bool expressions_static_holds ( translation& t, const operand& value, int32_t type );

	bool expressions_cast_binds ( translation& t, const operand& value, int32_t type, int32_t how );

	operand expressions_named_cast ( translation& t, int32_t how );

	operand expressions_decay_copy ( translation& t, int32_t given, int32_t place );

	operand expressions_functional_cast ( translation& t, int32_t type, int32_t place );

	operand expressions_temporary ( translation& t, int32_t type, int32_t place );

}