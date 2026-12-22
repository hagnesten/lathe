#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	operand padding_zero ( translation& t, int32_t place );

	void padding_cover ( translation& t, int32_t type, int64_t offset, stock::list < uint8_t >& covered );

}