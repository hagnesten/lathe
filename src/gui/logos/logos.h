#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define LOGOS_CPP_KEY "logo c++"

namespace gui {

	extern const uint8_t logos_cpp [ ];

	extern const int32_t logos_cpp_size;

	bool logos_cpp_pixels ( int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba );

}