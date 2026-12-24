#pragma once

#include "stock/strings/text/text.h"

#define FILLING_FILE "window.choice"
#define FILLING_FULL "full"
#define FILLING_WINDOWED "windowed"

namespace ship {

	bool filling_path ( const char* program, stock::text& out );

	bool filling_load ( const stock::text& path, bool fallback );

	bool filling_keep ( const stock::text& path, bool full );

}