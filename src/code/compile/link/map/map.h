#pragma once

#include "code/compile/link/linker/linker.h"

namespace code {

	struct map_line {

		int64_t address = 0;
		int32_t global = -1;

	};

	void map_write ( const link_state& s, stock::writer& out );

}