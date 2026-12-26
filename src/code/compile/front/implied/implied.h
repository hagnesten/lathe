#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	int32_t implied_function ( translation& t, int32_t record_index, int32_t name, bool moves, int32_t next );

	int32_t implied_assign ( translation& t, int32_t scope, int32_t name, int32_t found );

}