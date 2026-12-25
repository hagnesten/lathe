#pragma once

#include "stock/essentials/integers/integers.h"

#define LINKS_KNOWN 186

namespace stock {

	struct link_span {

		uint32_t first = 0;
		uint32_t last = 0;
		uint8_t link = 0;

	};

	extern const link_span links_known [ LINKS_KNOWN ];

}