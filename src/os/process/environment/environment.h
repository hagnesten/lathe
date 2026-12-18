#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

namespace os {

	bool environment_get ( const char* name, stock::text& out );

	bool environment_set ( const char* name, const char* value );

}