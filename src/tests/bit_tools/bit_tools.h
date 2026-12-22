#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

namespace tests {

	struct bit_writer {

		stock::list < uint8_t > bytes;
		uint64_t held = 0;
		int32_t count = 0;

	};

	void bits_put ( bit_writer& into, uint64_t value, int32_t bits );

}