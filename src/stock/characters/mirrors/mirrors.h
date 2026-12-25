#pragma once

#include "stock/essentials/integers/integers.h"

#define MIRRORS_KNOWN 428
#define MIRRORS_OPENS 1
#define MIRRORS_CLOSES 2

namespace stock {

	struct mirror_pair {

		uint32_t code = 0;
		uint32_t twin = 0;
		uint8_t bracket = 0;

	};

	extern const mirror_pair mirrors_known [ MIRRORS_KNOWN ];

}