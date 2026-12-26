#pragma once

#include "code/compile/front/unit/unit.h"

#define MODES_COUNT 18

namespace code {

	struct mode_name {

		const char* name;

		int32_t bytes;

		bool real;

	};

	extern const mode_name modes_known [ MODES_COUNT ];

	int32_t modes_of ( translation& t, int32_t type, int32_t mode, int32_t place );

}