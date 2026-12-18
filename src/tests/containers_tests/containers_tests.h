#pragma once

#include "tests/suite/suite.h"

#define CONTAINERS_KEYS 500
#define CONTAINERS_HASH_LATHE 0xEF1E672B6820D138ull

namespace tests {

	void table_matches_a_plain_array ( check& report );

	void table_holds_text_keys_in_order ( check& report );

	void group_keeps_each_member_once ( check& report );

	void ring_wraps_grows_and_keeps_order ( check& report );

	void pool_handles_go_stale_when_removed ( check& report );

	void arena_hands_out_aligned_memory_and_rewinds ( check& report );

	void hash_bytes_spreads_and_repeats ( check& report );

	void containers_tests ( suite& into );

}