#pragma once

#include "stock/essentials/integers/integers.h"

#define SCRIPTS_KNOWN 774

namespace stock {

	struct script_span {

		uint32_t first = 0;
		uint32_t last = 0;
		uint32_t script = 0;

	};

	extern const script_span scripts_known [ SCRIPTS_KNOWN ];

}