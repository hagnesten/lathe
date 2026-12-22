#pragma once

#include "stock/essentials/integers/integers.h"

#define BLOCK_PARTS 64

namespace image {

	extern const uint32_t parts_two [ BLOCK_PARTS ];

	extern const uint32_t parts_three [ BLOCK_PARTS ];

	extern const uint8_t parts_firsts [ 3 ] [ BLOCK_PARTS ];

	int32_t parts_of ( int32_t parts, int32_t which, int32_t pixel );

	int32_t parts_first ( int32_t parts, int32_t which, int32_t part );

}