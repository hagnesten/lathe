#pragma once

#include "tests/suite/suite.h"
#include "tests/acting_tests/acting_tests.h"
#include "net/replication/halting/halting.h"
#include "workshop/networking/networking.h"
#include "sdk/lathe/lathe.h"

#define HALTING_FRAME 4000000ll

namespace tests {

	struct halting_plan {

		int64_t from = 0;
		int64_t to = 0;
		lathe::flow flow;

	};

	const char* halting_header ( );

	const char* halting_code ( );

	void halting_presses ( void* given, int64_t start, int64_t length, lathe::input& out );

	bool halting_paused ( const world::world& in );

	void halting_ask ( workshop::network_play& playing, int32_t slot );

	void halting_order ( world::system_context& context );

	void halting_schedule ( world::schedule& plan, halting_plan& orders, world::phase when );

	uint64_t halting_hash ( const world::world& in, const net::net_catalog& catalog, const net::id_map& ids );

	void halting_seconds ( prediction_bench& bench, double seconds, double& ahead );

	void the_ticks_that_ran_are_counted ( check& report );

	void damaged_pauses_are_refused ( check& report );

	void a_pause_online_holds_every_player ( check& report );

	void a_player_who_pauses_alone_changes_nothing ( check& report );

	void players_follow_the_speed_of_the_server ( check& report );

	void a_player_asks_and_the_server_pauses ( check& report );

	void halting_tests ( suite& into );

}