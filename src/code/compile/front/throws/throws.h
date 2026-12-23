#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool throws_function ( translation& t, int32_t function_index );

	bool throws_ending ( translation& t, int32_t record_index );

	void throws_ended ( translation& t, int32_t type );

	operand throws_parse ( translation& t, bool& throws );

	operand throws_expression ( translation& t );

}