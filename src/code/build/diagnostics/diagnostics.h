#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "code/reflect/problems/problems.h"

namespace code {

	int32_t diagnostics_read ( const char* letters, int32_t size, problems& into );

	bool diagnostics_line ( const char* line, int32_t size, problems& into );

	bool diagnostics_number ( const char* letters, int32_t size, int32_t& out );

}