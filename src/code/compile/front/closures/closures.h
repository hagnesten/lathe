#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool closures_has_auto ( translation& t, int32_t type );

	int32_t closures_replace_auto ( translation& t, int32_t type, int32_t replacement );

	bool closures_is_exact ( const translation& t, int32_t type );
	int32_t closures_deduce ( translation& t, int32_t pattern, const operand& value );
	void closures_constrain ( translation& t, int32_t pattern, int32_t type );

	void closures_pointer ( translation& t, int32_t record_index, int32_t pointer );

	void closures_emit_entry ( translation& t, int32_t function_index );

}