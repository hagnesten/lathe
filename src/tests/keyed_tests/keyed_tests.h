#pragma once

#include "tests/suite/suite.h"
#include "world/cells/cells.h"

namespace tests {

	struct keyed_tally {

		int32_t count = 0;
		int32_t sword = 0;
		int32_t bow = 0;
		int32_t order = 0;
		int32_t known = 0;
		int32_t refused = 0;
		float far = 0.0f;
		int32_t owed = 0;

	};

	bool keyed_reads ( check& report, world::world& in, const char* lines, const char* wanted, const char* why );

	void keyed_scene ( check& report, world::world& in );

	void keyed_maps_are_changed_by_a_game ( check& report );

	void keyed_maps_with_wrong_keys_are_refused ( check& report );

	void keyed_tests ( suite& into );

}