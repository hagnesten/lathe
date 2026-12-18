#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

namespace workshop {

	bool starter_make ( const stock::text& folder, const stock::text& name, stock::text& project, stock::text& why );

	bool starter_write ( const stock::text& path, const char* letters, stock::text& why );

	bool starter_folder ( const stock::text& path, stock::text& why );

	bool starter_default_folder ( stock::text& out );

}