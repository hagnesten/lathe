#pragma once

#include "tests/suite/suite.h"

#define CONTAINERS_KEYS 500
#define CONTAINERS_HASH_LATHE 0xEF1E672B6820D138ull

namespace tests {

	struct containers_built {

		int32_t mark = 41;
		stock::text name = stock::text ( "built" );

	};

	struct containers_marked {

		int32_t mark = 7;

	};

	void table_matches_a_plain_array ( check& report );

	void table_holds_text_keys_in_order ( check& report );

	void group_keeps_each_member_once ( check& report );

	void ring_wraps_grows_and_keeps_order ( check& report );

	void pool_handles_go_stale_when_removed ( check& report );

	void arena_hands_out_aligned_memory_and_rewinds ( check& report );

	void shared_values_go_with_their_last_holder ( check& report );

	void hash_bytes_spreads_and_repeats ( check& report );

	void list_fills_plain_values_at_once ( check& report );

	void list_builds_other_values_one_by_one ( check& report );

	void list_fills_with_its_own_element ( check& report );

	void containers_tests ( suite& into );

}