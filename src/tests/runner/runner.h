#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

namespace tests {

	bool runner_wants ( const stock::text& only, const stock::text& name );

	bool runner_names ( const stock::text& only, const stock::text& name );

	int32_t run_all ( const char* only );

}