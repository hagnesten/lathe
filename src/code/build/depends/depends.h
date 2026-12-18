#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace code {

	bool depends_read ( const char* letters, int32_t size, stock::list < stock::text >& out );

}