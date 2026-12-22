#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	int32_t expressions_rest_list ( translation& t, int32_t place );

	operand expressions_rest_start ( translation& t, int32_t place );

	operand expressions_rest_next ( translation& t, int32_t place );

	operand expressions_rest_copy ( translation& t, int32_t place );

}