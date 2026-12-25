#pragma once

#include "stock/essentials/integers/integers.h"

#define COLLATING_TAILORS 45
#define COLLATING_ORDERS 114
#define COLLATING_LETTERS 2301
#define COLLATING_LETTER_CODES 6
#define COLLATING_LETTER_FIELDS 7
#define COLLATING_MOVED 5546
#define COLLATING_LETTERS_FROM 0x2380u

namespace stock {

	struct collating_tailor {

		const char* code = "";
		int32_t first = 0;
		int32_t letters = 0;
		int32_t order = 0;
		int32_t scripts = 0;

	};

	extern const collating_tailor collating_tailors [ COLLATING_TAILORS ];

	extern const uint32_t collating_orders [ COLLATING_ORDERS * 2 ];

	extern const uint32_t collating_letters [ COLLATING_LETTERS * COLLATING_LETTER_FIELDS ];

	extern const uint32_t collating_moved [ COLLATING_MOVED ];

}