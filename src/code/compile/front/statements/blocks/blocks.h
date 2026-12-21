#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	void statements_block ( translation& t );

	void statements_one ( translation& t );

	bool statements_starts_declaration ( translation& t );

}