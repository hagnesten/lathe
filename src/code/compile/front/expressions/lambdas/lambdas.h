#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	operand expressions_lambda ( translation& t );

	operand expressions_closure ( translation& t, int32_t record_index, int32_t function_index, const stock::list < int32_t >& explicit_captures, int32_t this_capture, int32_t this_place, int32_t capture_default, int32_t place, int32_t parameters_at, int32_t body, int32_t result );

	operand expressions_previewed ( translation& t, int32_t index );

	int32_t expressions_capture ( translation& t, int32_t emission_index, int32_t outer_index, int32_t field_index, bool by_reference, int32_t place );

	bool expressions_captures_address ( translation& t, const variable& outer, bool asked, int32_t place );

	operand expressions_captured ( translation& t, int32_t record_index, const stock::list < int32_t >& captures, int32_t place );

	int32_t expressions_closure_field ( translation& t, int32_t record_index, int32_t name, int32_t type, int32_t place );

}