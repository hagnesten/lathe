#pragma once

#include "stock/essentials/integers/integers.h"

#define WIDE_COUNT 504
#define WIDE_66 0x01
#define WIDE_F3 0x02
#define WIDE_F2 0x03
#define WIDE_PREFIX 0x03
#define WIDE_38 0x08
#define WIDE_3A 0x0C
#define WIDE_MAP_AT 2
#define WIDE_VEX 0x10
#define WIDE_SHORT 0x20
#define WIDE_W 0x80

namespace code {

	enum class wide_way : uint8_t {

		DONE,
		SPREAD,
		LISTED,
		LISTED_BACK,
		CLEARED,
		KEPT,
		TAKEN,
		PUT,
		NOTHING

	};

	struct wide_function {

		const char* name;
		wide_way way;
		const char* roles;
		char result;
		uint8_t form;
		uint8_t opcode;

	};

	extern const wide_function wide_functions [ WIDE_COUNT ];

	const wide_function* wide_named ( const char* name );

}