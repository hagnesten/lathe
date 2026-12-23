#pragma once

#include "tests/suite/suite.h"
#include "workshop/networking/networking.h"

#define BREACH_TESTS_SECONDS 30
#define BREACH_TESTS_SETTLE 3
#define BREACH_TESTS_BOTS 4
#define BREACH_TESTS_FIRE 1u
#define BREACH_TESTS_JUMP 2u

namespace tests {

	struct breach_board {

		int32_t round = 0;
		int32_t red = 0;
		int32_t blue = 0;
		int32_t frags = 0;
		bool found = false;

	};

	struct breach_presses {

		int64_t count = 0;
		uint32_t held = 0;

	};

	void breach_count ( breach_presses& of, const lathe::input& given );

	breach_board breach_read_board ( world::world& in );

	stock::text breach_state_hash ( const net::server_side& server );

	lathe::input breach_bot ( world::world& in, net::client_side& session, int64_t tick, int32_t index, bool firing );

	void breach_bots_agree_on_the_score ( check& report );

	void breach_tests ( suite& into );

}