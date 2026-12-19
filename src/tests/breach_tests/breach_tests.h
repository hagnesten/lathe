#pragma once

#include "tests/suite/suite.h"
#include "workshop/networking/networking.h"

#define BREACH_TESTS_SECONDS 30
#define BREACH_TESTS_SETTLE 3

namespace tests {

	struct breach_board {

		int32_t round = 0;
		int32_t red = 0;
		int32_t blue = 0;
		int32_t frags = 0;
		bool found = false;

	};

	breach_board breach_read_board ( world::world& in );

	stock::text breach_state_hash ( const net::server_side& server );

	void breach_bot ( world::world& in, net::client_side& session, int64_t tick, int32_t index, bool firing, uint8_t* out );

	void breach_bots_agree_on_the_score ( check& report );

	void breach_tests ( suite& into );

}