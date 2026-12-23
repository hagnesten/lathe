#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	struct compound_storage {

		bool lasting = false;
		bool constant = false;

	};

	void c_compound_storage ( translation& t, compound_storage& storage );

	operand c_compound ( translation& t, int32_t type, const compound_storage& storage, int32_t place );

	operand c_generic ( translation& t );

	operand c_same_types ( translation& t );

	operand c_choose ( translation& t );

}