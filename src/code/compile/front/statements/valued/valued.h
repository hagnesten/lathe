#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	operand statements_valued ( translation& t );

	bool statements_ends_in_value ( translation& t );

	operand statements_value ( translation& t );

}