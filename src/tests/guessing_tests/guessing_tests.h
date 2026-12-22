#pragma once

#include "tests/suite/suite.h"
#include "tests/prediction_tests/prediction_tests.h"

namespace tests {

	struct guessing_strike {

		world::entity who;
		int32_t target = -1;
		int32_t guess = 0;
		float far = 0.0f;
		int32_t spare = 0;

	};

	struct guessing_side {

		void* session = nullptr;
		bool client = false;
		bool silent = false;
		int32_t strikes = 0;
		int32_t guesses = 0;
		int32_t right = 0;
		int32_t wrong = 0;
		int64_t guessed_at = 0;
		int64_t answered_at = 0;

	};

	struct guessing_bench {

		prediction_bench match;
		guessing_side server;
		guessing_side client;
		world::entity runner;

		bool open ( check& report );

		void idle ( int32_t ticks );

		void shoot ( );

	};

	void guessing_fire ( world::system_context& context );

	void guessing_hear ( world::system_context& context );

	void a_hit_shows_at_once_and_is_confirmed ( check& report );

	void a_wrong_guess_is_withdrawn_and_counted ( check& report );

	void a_hit_the_client_missed_comes_from_the_server ( check& report );

	void guessing_tests ( suite& into );

}