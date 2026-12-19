#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/middle/evaluate/evaluate.h"

namespace code {

	bool constants_prepare ( void* context, int32_t symbol );

	bool constants_scalar ( translation& t, int32_t type );

	bool constants_call ( translation& t, int32_t function_index, const stock::list < operand >& arguments, int32_t place, operand& out );

}