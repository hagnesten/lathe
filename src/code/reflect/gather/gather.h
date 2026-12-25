#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "code/reflect/model/model.h"
#include "code/reflect/problems/problems.h"
#include "code/reflect/source/source.h"

namespace code {

	bool gather_module ( const char* module_name, const stock::list < stock::text >& paths, model& out, problems& report, const stock::list < source_define >* defines = nullptr );

	bool gather_is_header ( const stock::text& path );

	stock::text gather_forward_slashes ( const stock::text& path );

}