#pragma once

#include "tests/suite/suite.h"
#include "world/schedule/schedule.h"
#include "world/world/world.h"

namespace tests {

	struct sessions_world {

		world::world in;
		world::schedule plan;

	};

	void sessions_prepare ( sessions_world& made, bool server );

	world::entity sessions_avatar ( world::world& in, int32_t slot );

	void serve_reads_its_address_options ( check& report );

	void a_server_keeps_its_key_in_a_file ( check& report );

	void editor_plays_a_server_and_clients_in_process ( check& report );

	void the_game_view_shows_every_player ( check& report );

	void network_settings_are_kept_checked_and_used ( check& report );

	void hosted_play_takes_every_press_once ( check& report );

	void sessions_speed ( world::world& in, float speed );

	void sessions_short_presses ( check& report, int32_t rate, bool together );

	void presses_shorter_than_a_tick_reach_the_server_once ( check& report );

	void frames_slower_than_ticks_take_every_press_once ( check& report );

	void play_hosts_the_players_of_the_project ( check& report );

	void profiler_counts_the_networked_game ( check& report );

	void sessions_tests ( suite& into );

}