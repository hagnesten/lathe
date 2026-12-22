#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

namespace os {

	bool environment_get ( const char* name, stock::text& out );

	bool environment_set ( const char* name, const char* value );

	bool environment_search ( const char* const* names, int32_t count, stock::text& out );

}