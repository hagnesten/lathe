#pragma once

#include "tests/suite/suite.h"
#include "net/sessions/server_side/server_side.h"
#include "net/sessions/client_side/client_side.h"
#include "world/queries/queries.h"
#include "stock/numbers/random/random.h"

#define PEERS_PLAYERS 3
#define PEERS_THROWN_MOST 40
#define PEERS_ASKED 1000

namespace tests {

	struct peers_side {

		world::world in;
		world::schedule plan;
		world::query moved;
		int64_t asks_from = 0;
		int64_t asks_until = 0;

	};

	struct peers_guest {

		peers_side side;
		net::client_side session;
		lathe::input holding;
		int64_t turns = 0;

	};

	struct peers_bench {

		net::wire_hub hub;
		peers_side server;
		net::server_side authority;
		stock::list < peers_guest* > guests;
		stock::random_state luck;
		int64_t now = 1000000000ll;
		int64_t step = 0;
		int32_t rate = 64;

		peers_bench ( ) = default;

		peers_bench ( const peers_bench& ) = delete;

		peers_bench& operator = ( const peers_bench& ) = delete;

		~peers_bench ( );

		bool open ( check& report, int32_t delay, int32_t guesses );

		peers_guest* join ( check& report, int64_t delay );

		void play ( int32_t ticks );

		void settle ( );

	};

	struct peers_facts {

		int32_t joined = 0;
		int32_t left = 0;
		int32_t thrown = 0;
		int32_t landed = 0;
		int32_t moved = 0;
		int32_t ordered = 0;
		int32_t asked = 0;

	};

	void peers_prepare ( peers_side& side, int32_t rate );

	void peers_seats ( world::system_context& context );

	void peers_ask ( world::system_context& context );

	void peers_throw ( world::system_context& context );

	void peers_fall ( world::system_context& context );

	void peers_count ( world::system_context& context );

	peers_facts peers_read ( const world::world& in );

	bool peers_agree ( const peers_bench& bench, stock::text& how );

	void every_computer_runs_the_same_game ( check& report );

	void events_asked_for_on_the_tick_reach_every_computer_once ( check& report );

	void without_guesses_nothing_is_run_twice ( check& report );

	void a_player_joins_and_leaves_a_game_run_together ( check& report );

	void a_computer_that_differs_is_told_what_and_put_right ( check& report );

	void change_queries_see_the_same_after_a_rewind ( check& report );

	void damaged_frames_and_worlds_are_refused ( check& report );

	void peers_tests ( suite& into );

}