#pragma once

#include "stock/essentials/integers/integers.h"

#define CUSTOMS_LANGUAGES 64
#define CUSTOMS_MONTHS 12

namespace gui {

	struct custom_row {

		const char* code = "";
		const char* point = ".";
		const char* group = ",";
		const char* minus = "-";
		const char* share_before = "";
		const char* share_after = "%";
		const char* day = "";
		const char* day_long = "";
		const char* time = "";
		const char* morning = "";
		const char* evening = "";
		const char* months [ CUSTOMS_MONTHS ] = { };
		uint32_t zero = '0';
		int32_t grouped = 3;
		int32_t least = 1;

	};

	extern const custom_row customs_table [ CUSTOMS_LANGUAGES ];

}