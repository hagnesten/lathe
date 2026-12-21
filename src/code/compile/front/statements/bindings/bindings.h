#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	void statements_structured ( translation& t, bool by_reference, const operand* given, int32_t place );

	void statements_bind_tuple ( translation& t, const stock::list < int32_t >& names, const stock::list < int32_t >& places, const operand& whole, int32_t place );

	int32_t statements_std_template ( translation& t, const char* name );

}