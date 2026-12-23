#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	void statements_block ( translation& t );

	void statements_one ( translation& t );

	bool statements_expression ( translation& t );

	bool statements_wrapped_name ( const translation& t, int32_t open );

	bool statements_starts_declaration ( translation& t );

}