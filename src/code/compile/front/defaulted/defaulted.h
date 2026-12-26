#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool defaulted_copies ( const translation& t, int32_t function_index );

	bool defaulted_has_body ( const translation& t, int32_t function_index );

	void defaulted_shared ( translation& t, const operand& source, int32_t record_index, int32_t place );

	void defaulted_write ( translation& t, int32_t function_index );

}