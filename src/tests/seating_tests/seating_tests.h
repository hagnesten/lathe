#pragma once

#include "tests/suite/suite.h"
#include "play/session/session.h"
#include "sdk/lathe/lathe.h"

#define SEATING_ACTIONS "lathe actions 1\nplayers 3\naction move stick move\naction jump button 0\naction wave button\nbind move keys \"A\" \"D\" \"W\" \"S\"\nbind move stick left_x left_y dead 0.2\nbind jump key \"Space\"\nbind jump pad south\nbind wave pad north\n"

namespace tests {

	struct seating_bench {

		world::world authored;
		stock::list < code::module_entry > none;
		play::play_state play;
		input::device_frame frame;

		bool open ( check& report );

		void press ( int32_t pad, os::pad_button button, bool down );

		void key ( os::key which, bool down );

		const lathe::local_inputs& tick ( );

	};

	void players_join_with_the_device_they_press ( check& report );

	void a_player_who_leaves_makes_room ( check& report );

	void shared_games_rewind_and_replay ( check& report );

	void seating_tests ( suite& into );

}