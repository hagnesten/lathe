#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "play/session/session.h"
#include "net/sessions/server_side/server_side.h"
#include "net/sessions/client_side/client_side.h"
#include "tools/profiler/frames/frames.h"

#define NETWORKING_CLIENTS_MOST 4
#define NETWORKING_TICKS_MOST 36000
#define NETWORKING_FRAME_TICKS 4

namespace workshop {

	struct network_setup {

		int32_t clients = 2;
		net::sim_settings conditions;
		play::timing time;
		uint32_t whole = 0;

	};

	struct network_guest {

		play::play_state play;
		net::client_side session;

		network_guest ( ) = default;

		network_guest ( const network_guest& ) = delete;

		network_guest& operator = ( const network_guest& ) = delete;

	};

	struct network_play {

		bool running = false;
		net::wire_hub* hub = nullptr;
		play::play_state* served = nullptr;
		net::server_side* server = nullptr;
		stock::list < network_guest* > guests;
		int64_t now = 0;
		int64_t next = 0;
		int64_t ticks = 0;
		int64_t counted_sent = 0;
		int64_t counted_received = 0;

		network_play ( ) = default;

		network_play ( const network_play& ) = delete;

		network_play& operator = ( const network_play& ) = delete;

		~network_play ( );

	};

	void networking_register ( action_registry& registry );

	bool networking_start ( action_context& at, const action_values& given, action_result& out );

	bool networking_step ( action_context& at, const action_values& given, action_result& out );

	bool networking_stop ( action_context& at, const action_values& given, action_result& out );

	bool networking_begin ( network_play& of, const world::world& authored, const stock::list < code::module_entry >& modules, const network_setup& setup, stock::text& why );

	bool networking_tick ( network_play& of );

	void networking_frame ( network_play& of, int64_t now );

	void networking_end ( network_play& of );

	stock::text networking_report ( const network_play& of );

	void networking_counts ( network_play& of, tools::profile_counts& into );

}