#pragma once

#include "tests/suite/suite.h"
#include "tests/prediction_tests/prediction_tests.h"
#include "match/online/online.h"

#define ONLINE_TEST_FRAME 4000000ll

namespace tests {

	int32_t online_entry ( lathe::registry* into );

	struct online_bench {

		play::play_state alone;
		match::online game;
		input::device_frame held;
		int32_t rate = PREDICTION_RATE;

		bool open ( check& report, code::module_entry entry = online_entry );

		const uint8_t* network ( );

		uint32_t ended ( );

		void ask ( lathe::online_act act, const stock::text& address, const char* password );

		void host ( online_bench* const* benches, int32_t count, int64_t& now, const char* password );

		stock::text door ( ) const;

	};

	void online_hears ( world::system_context& context );

	int32_t online_request_type ( world::world& in );

	void online_seats ( world::system_context& context );

	void online_steps ( online_bench* const* benches, int32_t count, int64_t& now, int32_t frames );

	int32_t online_avatars ( world::world& in );

	void a_player_hosts_another_joins_and_both_come_back ( check& report );

	void joining_what_is_not_there_says_why ( check& report );

	void a_player_who_names_a_key_joins_no_other_server ( check& report );

	void a_shared_game_is_joined_by_its_code ( check& report );

	void two_players_who_seek_a_match_get_one ( check& report );

	void a_lost_player_comes_back_to_its_seat ( check& report );

	void a_password_and_a_full_server_turn_people_away ( check& report );

	void watchers_see_the_game_without_playing ( check& report );

	void watchers_are_kept_behind_the_players ( check& report );

	bool online_three ( check& report, online_bench* const* three, int64_t& now );

	void players_draw_from_the_seed_of_the_game_they_join ( check& report );

	void a_thousand_ticks_a_second_are_kept_at_sixty_frames ( check& report );

	void a_game_goes_on_when_its_host_leaves ( check& report );

	void a_game_too_busy_to_copy_every_second_is_copied_less_often ( check& report );

	void a_game_goes_on_when_its_host_is_lost ( check& report );

	void a_damaged_copy_for_the_next_host_is_refused ( check& report );

	void the_meter_names_what_is_wrong ( check& report );

	void a_press_is_followed_to_the_picture_and_the_answer ( check& report );

	void a_press_online_is_answered_after_the_round_trip ( check& report );

	void requests_need_the_right_the_server_gave ( check& report );

	void the_host_password_opens_every_right ( check& report );

	void seating_answers_no_damaged_message ( check& report );

	void online_tests ( suite& into );

}