#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool closures_has_auto ( translation& t, int32_t type );

	int32_t closures_replace_auto ( translation& t, int32_t type, int32_t replacement );

	bool closures_is_exact ( const translation& t, int32_t type );
	int32_t closures_deduce ( translation& t, int32_t pattern, const operand& value );
	void closures_constrain ( translation& t, int32_t pattern, int32_t type );

	void closures_precapture ( translation& t, int32_t first, int32_t end, int32_t capture_default, stock::list < int32_t >& explicit_captures, bool& needs_this );

	void closures_pointer ( translation& t, int32_t record_index, int32_t pointer );

	void closures_emit_entry ( translation& t, int32_t function_index );

	operand closures_call ( translation& t, const operand& closure, stock::list < operand >& arguments, int32_t place );

	int32_t closures_pick ( translation& t, int32_t generic, const stock::list < operand >& arguments, int32_t place );

	int32_t closures_instance ( translation& t, int32_t generic, const stock::list < int32_t >& types, const stock::list < int32_t >& names, int32_t place );

}