#pragma once
#include "code/compile/front/unit/unit.h"

namespace code {

	bool expressions_names_entity ( const translation& t, int32_t first, int32_t end );
	int32_t expressions_value_type ( translation& t, const operand& value );
	int32_t expressions_named_type ( translation& t, int32_t end );
	int32_t expressions_type_of ( translation& t, const operand& value, int32_t first, int32_t end );
	int32_t expressions_asked_type ( translation& t );

}