#pragma once

#include "tests/suite/suite.h"
#include "play/session/session.h"

#define ANSWERING_SPEED 8.0
#define ANSWERING_START 2000000000ll
#define ANSWERING_TICK 50000000ll

namespace tests {

	struct answering_bench {

		world::world authored;
		play::play_state played;
		input::device_frame frame;
		world::entity runner;
		stock::text root;

		bool open ( check& report );

		void close ( );

		void press ( int64_t at );

		void window ( int64_t from, int64_t length );

		double place ( ) const;

	};

	void answering_runs ( world::system_context& at );

	void a_press_shows_on_the_next_picture ( check& report );

	void running_ahead_leaves_the_game_as_it_was ( check& report );

	void a_sound_played_ahead_plays_once ( check& report );

	void answering_tests ( suite& into );

}