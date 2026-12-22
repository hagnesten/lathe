#pragma once

#include "tests/suite/suite.h"
#include "match/online/online.h"

#define ONLINE_TEST_FRAME 4000000ll

namespace tests {

	struct online_bench {

		play::play_state alone;
		match::online game;
		input::device_frame held;

		bool open ( check& report );

		const uint8_t* network ( );

		uint32_t ended ( );

	};

	int32_t online_entry ( lathe::registry* into );

	void online_seats ( world::system_context& context );

	void online_steps ( online_bench* const* benches, int32_t count, int64_t& now, int32_t frames );

	int32_t online_avatars ( world::world& in );

	void a_player_hosts_another_joins_and_both_come_back ( check& report );

	void joining_what_is_not_there_says_why ( check& report );

	void online_tests ( suite& into );

}