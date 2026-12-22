#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "play/session/session.h"
#include "net/sessions/server_side/server_side.h"
#include "net/sessions/client_side/client_side.h"
#include "net/sessions/rules/rules.h"
#include "tools/profiler/frames/frames.h"

namespace workshop {

	struct network_setup {

		int32_t clients = 2;
		net::sim_settings conditions;
		play::timing time;
		net::session_rules rules;
		uint32_t whole = 0;
		play::play_state* first = nullptr;

	};

	struct network_guest {

		play::play_state own;
		play::play_state* play = nullptr;
		net::client_side session;

		network_guest ( ) = default;

		network_guest ( const network_guest& ) = delete;

		network_guest& operator = ( const network_guest& ) = delete;

	};

	struct network_hand {

		play::play_state* play = nullptr;
		const input::device_frame* held = nullptr;
		int64_t ahead = 0;

	};

	struct network_play {

		bool running = false;
		net::wire_hub* hub = nullptr;
		play::play_state* served = nullptr;
		net::server_side* server = nullptr;
		stock::list < network_guest* > guests;
		network_setup setup;
		int32_t steered = 0;
		int64_t now = 0;
		int64_t waited = 0;
		int64_t counted_sent = 0;
		int64_t counted_received = 0;
		net::shot picked;
		world::world_replay tape;
		bool recording = false;

		network_play ( ) = default;

		network_play ( const network_play& ) = delete;

		network_play& operator = ( const network_play& ) = delete;

		~network_play ( );

	};

	void networking_register ( action_registry& registry );

	bool networking_open ( action_context& at, const action_values& given, action_result& out );

	bool networking_begin ( network_play& of, const world::world& authored, const stock::list < code::module_entry >& modules, const network_setup& setup, stock::text& why );

	bool networking_tick ( network_play& of, const input::device_frame* held );

	void networking_record ( network_play& of );

	void networking_record_tick ( network_play& of );

	void networking_record_end ( network_play& of );

	void networking_sample ( void* given, int64_t start, int64_t length, lathe::input& out );

	int64_t networking_unread ( const network_play& of, int64_t until );

	bool networking_ahead ( network_play& of, network_guest& guest, const input::device_frame& held );

	double networking_part ( const network_play& of, const network_guest& guest );

	bool networking_again ( network_play& of, const world::world& authored, const stock::list < code::module_entry >& modules, stock::text& why );

	void networking_end ( network_play& of );

	int32_t networking_player ( const network_play& of, int32_t slot );

	stock::text networking_report ( const network_play& of );

	void networking_describe ( const network_guest& guest, stock::writer& out );

	void networking_counts ( network_play& of, tools::profile_counts& into );

}