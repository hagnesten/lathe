#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool throws_function ( translation& t, int32_t function_index );

	operand throws_parse ( translation& t, bool& throws );

	operand throws_expression ( translation& t );

}