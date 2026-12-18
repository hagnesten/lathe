#pragma once

#include "parts/parts.h"

namespace ember {

	void chance_seed ( arena_state& state, uint64_t seed );

	uint32_t chance_next ( arena_state& state );

	float chance_unit ( arena_state& state );

	float chance_between ( arena_state& state, float low, float high );

	uint32_t chance_below ( arena_state& state, uint32_t bound );

	int32_t chance_range ( arena_state& state, int32_t low, int32_t high );

	void chance_direction ( arena_state& state, float& x, float& y );

}