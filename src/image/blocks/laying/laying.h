#pragma once

#include "stock/essentials/integers/integers.h"

namespace image {

	struct laid_bits {

		uint64_t halves [ 2 ] = { };
		int32_t at = 0;

		void put ( uint32_t value, int32_t count );

		void close ( uint8_t* to ) const;

	};

}