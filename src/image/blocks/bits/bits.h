#pragma once

#include "stock/essentials/integers/integers.h"

namespace image {

	struct block_bits {

		uint64_t low = 0;
		uint64_t high = 0;

		block_bits ( const uint8_t* block );

		uint32_t take ( int32_t count );

	};

}