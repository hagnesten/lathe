#pragma once

#include "stock/essentials/integers/integers.h"

#define SYLLABLES_KNOWN 1106

namespace stock {

	struct syllable_span {

		uint32_t first = 0;
		uint32_t last = 0;
		uint8_t part = 0;
		uint8_t side = 0;

	};

	extern const syllable_span syllables_known [ SYLLABLES_KNOWN ];

}