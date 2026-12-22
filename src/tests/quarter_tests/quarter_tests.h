#pragma once

#include "tests/suite/suite.h"
#include "ship/player/player.h"

#define QUARTER_TESTS_TICKS 600

namespace tests {

	struct quarter_move {

		int32_t tick = 0;
		const char* action = nullptr;
		int32_t ticks = 1;
		float x = 0.0f;

	};

	struct quarter_check {

		int32_t tick = 0;
		int32_t lit = 0;
		int32_t turns = 0;
		const char* said = nullptr;

	};

	bool quarter_lamps ( const world::world& in, int32_t& lit, int32_t& turns );

	uint64_t quarter_places ( const world::world& in, uint64_t seed );

	void quarter_climbs_by_turning ( check& report );

	void quarter_tests ( suite& into );

}