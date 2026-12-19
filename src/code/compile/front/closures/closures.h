#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool closures_has_auto ( translation& t, int32_t type );

	int32_t closures_replace_auto ( translation& t, int32_t type, int32_t replacement );

	void closures_precapture ( translation& t, int32_t first, int32_t end, int32_t capture_default, stock::list < int32_t >& explicit_captures, bool& needs_this );

	operand closures_call ( translation& t, const operand& closure, stock::list < operand >& arguments, int32_t place );

	int32_t closures_instance ( translation& t, int32_t generic, const stock::list < int32_t >& types, const stock::list < int32_t >& names, int32_t place );

}