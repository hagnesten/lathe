#pragma once

#include "stock/essentials/integers/integers.h"

namespace films {

	struct flat_bits {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		bool over = false;

	};

	uint32_t flat_take ( flat_bits& from, int32_t count );

	bool flat_flag ( flat_bits& from );

	int32_t flat_number ( flat_bits& from, int32_t count );

	int32_t flat_signed ( flat_bits& from, int32_t count );

	int32_t flat_folded ( flat_bits& from, int32_t count );

	int32_t flat_below ( flat_bits& from, int32_t most );

	uint32_t flat_long ( flat_bits& from );

	void flat_even ( flat_bits& from );

}