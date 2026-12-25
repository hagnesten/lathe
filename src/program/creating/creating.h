#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace program {

	int32_t creating_run ( const stock::list < stock::text >& arguments );

	int32_t creating_code ( const stock::list < stock::text >& arguments );

}