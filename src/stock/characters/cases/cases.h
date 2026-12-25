#pragma once

#include "stock/essentials/integers/integers.h"

#define CASES_UPPER 205
#define CASES_LOWER 187
#define CASES_FOLD 210

namespace stock {

	struct case_span {

		uint32_t first = 0;
		uint32_t last = 0;
		uint32_t step = 1;
		int32_t change = 0;

	};

	extern const case_span cases_upper [ CASES_UPPER ];
	extern const case_span cases_lower [ CASES_LOWER ];
	extern const case_span cases_fold [ CASES_FOLD ];

}