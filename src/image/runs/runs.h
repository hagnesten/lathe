#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

namespace image {

	bool runs_unpack ( const uint8_t* from, int64_t size, int64_t want, stock::list < uint8_t >& out, int64_t& used, int32_t unit = 1 );

}