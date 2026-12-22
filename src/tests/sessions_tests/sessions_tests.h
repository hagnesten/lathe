#pragma once

#include "tests/suite/suite.h"
#include "net/sessions/listening/listening.h"

namespace tests {

	struct sessions_world {

		world::world in;
		world::schedule plan;

	};

	void sessions_prepare ( sessions_world& made, bool server );

	world::entity sessions_avatar ( world::world& in, int32_t slot );

	void listen_server_plays_a_local_and_a_remote_client ( check& report );

	void serve_reads_its_address_options ( check& report );

	void editor_plays_a_server_and_clients_in_process ( check& report );

	void network_settings_are_kept_checked_and_used ( check& report );

	void hosted_play_takes_every_press_once ( check& report );

	void play_hosts_the_players_of_the_project ( check& report );

	void profiler_counts_the_networked_game ( check& report );

	void sessions_tests ( suite& into );

}