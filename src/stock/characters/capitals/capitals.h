#pragma once

#include "stock/essentials/integers/integers.h"

#define LONG_CAPITALS 102
#define LONG_CAPITAL_CODES 3

namespace stock {

	struct long_capital {

		uint32_t code = 0;
		uint32_t made [ LONG_CAPITAL_CODES ] = { };

	};

	extern const long_capital long_capitals [ LONG_CAPITALS ];

}