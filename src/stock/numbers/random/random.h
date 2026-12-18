#pragma once

#include "stock/essentials/integers/integers.h"

namespace stock {

	struct random_state {

		uint64_t state = 0;
		uint64_t increment = 1;

	};

	random_state random_seeded ( uint64_t seed, uint64_t stream = 0 );

	uint32_t random_next ( random_state& from );

	uint32_t random_below ( random_state& from, uint32_t bound );

	int32_t random_range ( random_state& from, int32_t least, int32_t most );

	float random_unit ( random_state& from );

	float random_between ( random_state& from, float least, float most );

	bool random_chance ( random_state& from, float odds );

}