#pragma once

#include "tests/suite/suite.h"
#include "net/relay/rooms/rooms.h"
#include "net/relay/routes/routes.h"
#include "net/relay/lobby/lobby.h"
#include "net/transport/endpoint/endpoint.h"

#define RELAY_TEST_STEP 20000000ll
#define RELAY_TEST_START 1000000000ll

namespace tests {

	struct relay_bench {

		net::wire_hub hub;
		net::net_wire post;
		net::relay relay;
		net::endpoint host;
		net::endpoint guest;
		int64_t now = RELAY_TEST_START;

	};

	struct relay_street {

		net::relay relay;
		os::net_address at;
		net::route ways [ 2 ];
		os::net_address homes [ 2 ];
		bool open = true;
		int64_t now = RELAY_TEST_START;
		stock::list < uint8_t > got [ 2 ];

	};

	struct relay_crowd {

		net::relay relay;
		stock::list < net::relay_wish > wishes;
		stock::list < net::note > told;
		int64_t now = RELAY_TEST_START;

	};

	struct relay_board {

		net::relay relay;
		net::net_wire post;
		net::lobby seen;
		int64_t now = RELAY_TEST_START;

	};

	bool relay_entropy ( void* into, int64_t size );

	os::net_address relay_home ( int32_t which );

	bool relay_open ( relay_bench& bench, bool hidden );

	void relay_play ( relay_bench& bench, double seconds );

	bool relay_talk ( relay_bench& bench, const char* words );

	void relay_street_pass ( relay_street& street, const stock::list < net::relay_sent >& sent, const os::net_address& from );

	void relay_street_play ( relay_street& street, double seconds );

	bool relay_street_say ( relay_street& street, int32_t from, const char* words );

	net::note relay_answer ( net::relay& of, const net::note& asked, const os::net_address& from, int64_t now );

	net::note relay_asked ( net::relay& of, net::note asked, const os::net_address& from, int64_t now );

	void players_meet_by_a_code_and_then_talk_straight ( check& report );

	void a_hidden_game_tells_nobody_an_address ( check& report );

	void a_blocked_path_goes_back_through_the_relay ( check& report );

	void a_game_keeps_its_code_when_the_relay_starts_again ( check& report );

	void a_player_whose_address_changes_keeps_its_place ( check& report );

	void codes_cannot_be_guessed_quickly ( check& report );

	void a_relay_keeps_to_its_limits ( check& report );

	void a_relay_answers_strangers_with_no_more_than_they_sent ( check& report );

	void relay_board_play ( relay_board& board, double seconds );

	void shared_games_are_found_by_those_who_can_play_them ( check& report );

	bool relay_crowd_open ( relay_crowd& crowd, uint64_t luck );

	void relay_crowd_add ( relay_crowd& crowd, int32_t skill, uint8_t players, uint64_t group = 0, uint8_t group_players = 1 );

	void relay_crowd_play ( relay_crowd& crowd, double seconds );

	int32_t relay_crowd_matched ( const relay_crowd& crowd );

	bool relay_crowd_together ( const relay_crowd& crowd, int32_t a, int32_t b );

	net::note relay_crowd_host ( relay_crowd& crowd, int32_t which, uint64_t kind = 0 );

	void players_near_in_skill_are_matched ( check& report );

	void friends_are_matched_together ( check& report );

	void a_match_whose_host_never_opens_is_made_again ( check& report );

	void a_waiting_server_takes_a_match_before_a_player_has_to_host ( check& report );

	void damaged_notes_are_refused ( check& report );

	void relay_tests ( suite& into );

}