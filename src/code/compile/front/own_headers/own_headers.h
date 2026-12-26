#pragma once

#include "code/compile/front/expand/expand.h"

#define OWN_HEADERS_FOLDER "<lathe>"
#define OWN_HEADERS_COUNT 24

namespace code {

	enum class own_place : uint8_t {

		BEHIND_SYSTEM,
		BEFORE_WINDOWS,
		BEFORE_LINUX,
		BEFORE_ARM,
		BEFORE_X64_LINUX

	};

	struct own_header {

		const char* path = nullptr;
		const char* letters = nullptr;

		own_place place = own_place::BEHIND_SYSTEM;

		int32_t year = 0;

	};

	extern const own_header own_headers [ OWN_HEADERS_COUNT ];

	const char* own_headers_text ( const stock::text& path );

	bool own_headers_find ( const expander& into, const stock::text& asked, bool behind, stock::text& found );

}