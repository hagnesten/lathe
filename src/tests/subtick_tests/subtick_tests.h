#pragma once

#include "tests/suite/suite.h"
#include "input/actions/actions.h"
#include "input/moments/moments.h"

#define SUBTICK_LENGTH 15625000ll
#define SUBTICK_START 1000000000ll
#define SUBTICK_GYRO "lathe actions 1\naction look stick look\naction fire button 0\naction zoom button 1\nbind look gyro scale 2 pad_number 1 chord pad left_trigger\nbind fire pad right_trigger\nbind zoom pad left_trigger\n"
#define SUBTICK_ACTIONS "lathe actions 1\naction move stick move\naction look stick look\naction fire button 0\naction jump button 1\naction use button 2 whole\nbind move keys \"A\" \"D\" \"W\" \"S\"\nbind look motion scale 0.001\nbind fire key \"J\"\nbind jump key \"Space\"\nbind use key \"E\"\n"

namespace tests {

	struct subtick_bench {

		input::action_map map;
		input::action_player player;
		input::device_frame frame;
		input::moment_rules rules;
		int64_t now = SUBTICK_START;

		bool open ( check& report );

		void key ( const char* name, bool down, int64_t at );

		void motion ( float dx, float dy, int64_t at );

		lathe::input tick ( int64_t length );

	};

	bool subtick_near ( float value, double wanted, double off );

	void subtick_events_land_in_their_ticks ( check& report );

	void walking_covers_the_same_ground_at_every_tick_rate ( check& report );

	void holds_and_taps_act_at_their_moment_at_every_tick_rate ( check& report );

	void a_pressed_way_turns_on_and_off_at_its_moment ( check& report );

	void a_press_during_a_flick_keeps_the_exact_aim ( check& report );

	void tilting_a_pad_turns_the_aim_at_its_moment ( check& report );

	void changes_past_the_limit_are_counted ( check& report );

	void whole_actions_and_sub_tick_off_start_with_the_tick ( check& report );

	void play_ticks_fill_sub_tick_events ( check& report );

	void replays_keep_sub_tick_events ( check& report );

	void input_commands_carry_sub_tick_events ( check& report );

	void input_commands_refuse_forged_moments ( check& report );

	void lag_compensation_rewinds_to_the_fraction ( check& report );

	void subtick_tests ( suite& into );

}