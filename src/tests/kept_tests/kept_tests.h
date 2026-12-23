#pragma once

#include "world/world/world.h"
#include "tests/suite/suite.h"

namespace tests {

	struct kept_tally {

		int32_t letters = 0;
		int32_t first = 0;
		int32_t marks = 0;
		int32_t sum = 0;
		int32_t last = 0;
		int32_t refused = 0;

	};

	void kept_text_and_lists_are_changed_by_a_game ( check& report );

	int32_t kept_type ( world::world& in );

	stock::text kept_words ( const world::world& in, uint32_t scene );

	void kept_lists_are_written_as_values ( check& report );

	void kept_lists_follow_their_entities ( check& report );

	void kept_tests ( suite& into );

}