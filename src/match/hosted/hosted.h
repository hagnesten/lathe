#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "code/loader/host/host.h"
#include "play/session/session.h"
#include "net/sessions/server_side/server_side.h"
#include "net/sessions/rules/rules.h"

#define HOSTED_TICKS_MOST 4
#define HOSTED_RELAY_PORT 27016
#define HOSTED_LOAD_HALF 0.5

namespace match {

	struct match_game {

		stock::list < uint8_t > world;
		bool fresh = true;
		const world::world* authored = nullptr;
		stock::list < code::module_entry > modules;
		play::timing time;
		play::meeting_rules layers;
		net::session_rules rules;
		stock::text password;
		stock::text host_password;
		uint8_t identity [ PACKETS_KEY_BYTES ] = { };
		input::press_rules presses;
		stock::text root;
		net::level_pack level;

	};

	struct hosted {

		play::play_state play;
		net::server_side server;
		int64_t next_at = 0;
		stock::text listed;
		stock::text details;
		stock::text matches;

		hosted ( ) = default;

		hosted ( const hosted& ) = delete;

		hosted& operator = ( const hosted& ) = delete;

		~hosted ( );

	};

	bool hosted_open ( hosted& of, const match_game& game, const net::sim_settings& conditions, const os::net_address* at, net::wire_hub* hub, stock::text& why );

	bool hosted_tick ( hosted& of, int64_t now );

	bool hosted_timed_tick ( hosted& of, int64_t now );

	bool hosted_update ( hosted& of, int64_t now );

	bool hosted_share ( hosted& of, const net::session_rules& rules, const stock::text& code, int64_t now, stock::text& why );

	void hosted_list ( hosted& of );

	bool hosted_relay ( const net::session_rules& rules, os::net_address& out, stock::text& why );

	os::net_address hosted_door ( const hosted& of );

	void hosted_close ( hosted& of, int64_t now );

	bool hosted_simulated ( const net::sim_settings& conditions );

}