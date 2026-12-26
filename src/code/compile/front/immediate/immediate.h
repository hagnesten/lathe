#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool immediate_reads_variable ( const translation& t, int32_t value );

	bool immediate_refused ( translation& t, int32_t function_index, const stock::list < operand >& arguments, int32_t place );

	bool immediate_closure ( const translation& t, int32_t function_index );

	bool immediate_applies ( const translation& t, int32_t function_index, const stock::list < operand >& arguments );

	void immediate_write ( translation& t, int32_t address, const ir_symbol& value );

	operand immediate_call ( translation& t, int32_t function_index, int32_t object, int32_t object_type, stock::list < operand >& arguments, int32_t place );

}