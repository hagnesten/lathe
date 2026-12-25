#pragma once

#include "stock/essentials/integers/integers.h"

#define TONGUES_COUNT 42

namespace gui {

	struct tongue_row {

		const char* code = "";
		const char* name = "";
		const char* own = "";

	};

	extern const tongue_row tongues_table [ TONGUES_COUNT ];

	const tongue_row* tongues_find ( const char* code );

}