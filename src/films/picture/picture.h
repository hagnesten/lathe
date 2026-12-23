#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

namespace films {

	struct raw_picture {

		int32_t width = 0;
		int32_t height = 0;
		int32_t across = 0;
		int32_t down = 0;
		int32_t depth = 0;
		int32_t space = 0;
		bool full = false;
		int32_t strides [ 3 ] = { };
		stock::list < uint16_t > planes [ 3 ];

	};

}