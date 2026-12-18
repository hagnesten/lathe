#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define BRUSHES_NONE 0
#define BRUSHES_PAINT 1
#define BRUSHES_ERASE 2
#define BRUSHES_FILL 3

namespace workshop {

	struct tile_brush {

		int32_t tool = BRUSHES_NONE;
		uint32_t tile = 1;
		bool stroking = false;
		uint64_t id = 0;
		stock::text before;
		int32_t last_x = -1;
		int32_t last_y = -1;
		int32_t painted = 0;

	};

}