#pragma once

#include "code/compile/front/expand/expand.h"

#define OWN_HEADERS_FOLDER "<lathe>"

namespace code {

	struct own_header {

		const char* path = nullptr;
		const char* letters = nullptr;

		bool before_system = false;

	};

	const char* own_headers_text ( const stock::text& path );

	bool own_headers_find ( const expander& into, const stock::text& asked, bool before_system, stock::text& found );

}