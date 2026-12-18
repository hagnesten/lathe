#pragma once

#include "base/types/types.h"
#include "base/text/text.h"

namespace host {

	bool environment_get ( const char* name, base::text& out );

	bool environment_set ( const char* name, const char* value );

}