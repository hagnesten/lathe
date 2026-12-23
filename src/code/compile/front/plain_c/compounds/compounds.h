#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	operand c_compound ( translation& t, int32_t type, int32_t place );

	operand c_generic ( translation& t );

	operand c_same_types ( translation& t );

	operand c_choose ( translation& t );

}