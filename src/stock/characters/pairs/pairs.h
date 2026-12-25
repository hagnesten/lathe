#pragma once

#include "stock/essentials/integers/integers.h"

#define PAIRS_APART 2081
#define PAIRS_JOINED 961

namespace stock {

	struct letter_pair {

		uint32_t whole = 0;
		uint32_t first = 0;
		uint32_t second = 0;

	};

	extern const letter_pair pairs_apart [ PAIRS_APART ];
	extern const uint16_t pairs_joined [ PAIRS_JOINED ];

}