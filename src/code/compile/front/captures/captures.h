#pragma once

#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/unit/unit.h"

namespace code {

	int32_t captures_field ( translation& t, int32_t record_index, int32_t name, int32_t type, int32_t place );

	bool captures_by_address ( translation& t, const variable& outer, bool asked, int32_t place );

	int32_t captures_variable ( translation& t, int32_t record_index, int32_t outside, int32_t named, bool reference, int32_t place );

	bool captures_object ( translation& t, int32_t record_index, int32_t outside, bool copies, int32_t place );

	int32_t captures_local ( translation& t, int32_t emission_index, const capture& given );

	void captures_show ( translation& t, int32_t emission_index );

	int32_t captures_reach ( translation& t, int32_t emission_index, int32_t variable_index, int32_t place );

	bool captures_this ( translation& t, int32_t emission_index, int32_t place );

	int32_t captures_this_type ( const translation& t, int32_t emission_index );

	bool captures_uses_object ( const translation& t, int32_t found );

	void captures_ahead ( translation& t, int32_t record_index, int32_t first, int32_t end, int32_t capture_default, const declarator& named );

	void captures_store ( translation& t, const capture& given, int32_t address, int32_t place );

	void captures_start ( translation& t, const capture& given, int32_t address );

	operand captures_build ( translation& t, int32_t record_index, int32_t place );

}