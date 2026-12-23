#pragma once

#include "tests/suite/suite.h"
#include "os/network/tcp/tcp.h"
#include "match/feeding/feeding.h"

#define MATCH_FEED_TEST_WAIT 2000000000ll

namespace tests {

	int32_t match_feed_type ( world::world& in, bool resource );

	stock::text match_feed_take ( check& report, match::match_feed& from, world::world& in, os::tcp_socket& at, int64_t& now );

	void a_match_feed_posts_the_chosen_components ( check& report );

	void a_match_feed_sends_lists_and_maps ( check& report );

	void a_match_feed_lives_with_a_program_that_is_not_there ( check& report );

	void match_feed_tests ( suite& into );

}