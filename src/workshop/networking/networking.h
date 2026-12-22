#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "play/session/session.h"
#include "match/hosted/hosted.h"
#include "match/joined/joined.h"
#include "tools/profiler/frames/frames.h"

namespace workshop {

	struct network_setup {

		int32_t clients = 2;
		net::sim_settings conditions;
		play::timing time;
		play::meeting_rules layers;
		net::session_rules rules;
		input::press_rules presses;
		play::play_state* first = nullptr;

	};

	enum class network_page : uint8_t {

		SHOTS,
		GUESSES,
		EVENTS,
		HIDDEN,
		CONNECTIONS

	};

	inline constexpr const char* networking_pages [ ] = { "shots", "guesses", "events", "hidden", "connections" };

	struct network_log {

		stock::text name;
		stock::list < play::telling_line > lines;

	};

	struct network_play {

		bool running = false;
		net::wire_hub* hub = nullptr;
		match::hosted* served = nullptr;
		stock::list < match::joined* > guests;
		network_setup setup;
		int32_t steered = 0;
		int64_t now = 0;
		int64_t ran = 0;
		int64_t waited = 0;
		int64_t counted_sent = 0;
		int64_t counted_received = 0;
		net::shot picked;
		network_page page = network_page::SHOTS;
		bool guesses_all = false;
		int64_t guess_tick = -1;
		int32_t guess_player = 0;
		world::world_replay tape;
		bool recording = false;
		stock::list < network_log > told;

		network_play ( ) = default;

		network_play ( const network_play& ) = delete;

		network_play& operator = ( const network_play& ) = delete;

		~network_play ( );

	};

	void networking_register ( action_registry& registry );

	bool networking_open ( action_context& at, const action_values& given, action_result& out );

	bool networking_show ( action_context& at, const action_values& given, action_result& out );

	bool networking_begin ( network_play& of, const world::world& authored, const stock::list < code::module_entry >& modules, const network_setup& setup, stock::text& why );

	bool networking_tick ( network_play& of, const input::device_frame* held );

	void networking_record ( network_play& of );

	void networking_record_tick ( network_play& of );

	void networking_record_end ( network_play& of );

	int64_t networking_unread ( const network_play& of, int64_t until );

	int64_t networking_now ( const network_play& of );

	bool networking_again ( network_play& of, const world::world& authored, const stock::list < code::module_entry >& modules, stock::text& why );

	void networking_share ( network_play& of, const world::world& authored );

	void networking_forget ( network_play& of, const stock::text& path );

	void networking_end ( network_play& of );

	void networking_keep_logs ( network_play& of );

	int32_t networking_player ( const network_play& of, int32_t slot );

	void networking_server ( const network_play& of, stock::writer& out );

	stock::text networking_report ( const network_play& of );

	void networking_describe ( const match::joined& guest, stock::writer& out );

	void networking_counts ( network_play& of, tools::profile_counts& into );

}