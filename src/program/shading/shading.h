#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace program {

	bool shading_import ( void* context, const char* name, const char* from, stock::text& path, stock::text& source );

	int32_t shading_run ( const stock::list < stock::text >& arguments );

}