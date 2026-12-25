#pragma once

#include "basics.h"
#include "input.h"

namespace lathe {

	struct net_entity {

		uint32_t id = 0;
		int32_t owner = -1;
		float priority = 1.0f;
		float distance = 0.0f;

	};

	struct net_input {

		vector2 move;
		vector2 look;
		float axes [ LATHE_INPUT_AXES ] = { };
		uint32_t buttons = 0;
		uint32_t pressed = 0;
		vector2 aim;
		vector2 start_move;
		vector2 start_aim;
		uint32_t start_buttons = 0;
		uint32_t lost = 0;
		uint32_t event_count = 0;
		input_event events [ LATHE_INPUT_EVENTS ];

	};

	enum network_role : uint32_t {

		NETWORK_OFFLINE = 0,
		NETWORK_SERVER = 1,
		NETWORK_CLIENT = 2

	};

	enum network_end : uint32_t {

		NETWORK_END_NONE = 0,
		NETWORK_END_LEFT = 1,
		NETWORK_END_CLOSED = 2,
		NETWORK_END_LOST = 3,
		NETWORK_END_FULL = 4,
		NETWORK_END_VERSION = 5,
		NETWORK_END_STRANGER = 6,
		NETWORK_END_FAILED = 7,
		NETWORK_END_PASSWORD = 8,
		NETWORK_END_REMOVED = 9,
		NETWORK_END_LEVEL = 10,
		NETWORK_END_CODE = 11

	};

	enum lobby_state : uint32_t {

		LOBBY_CLOSED = 0,
		LOBBY_LOOKING = 1,
		LOBBY_LISTED = 2,
		LOBBY_SEEKING = 3,
		LOBBY_MATCHED = 4,
		LOBBY_FAILED = 5

	};

	struct network {

		int32_t slot = -1;
		uint32_t role = NETWORK_OFFLINE;
		int64_t server_tick = 0;
		float rtt = 0.0f;
		float delay = 0.0f;
		int32_t clients = 0;
		uint32_t corrections = 0;
		uint32_t guesses = 0;
		uint32_t wrong_guesses = 0;
		bool joining = false;
		bool watching = false;
		bool spare [ 2 ] = { };
		uint32_t ended = NETWORK_END_NONE;
		int64_t level_files = 0;
		int64_t level_bytes = 0;
		int64_t level_got = 0;
		uint32_t lobby = LOBBY_CLOSED;
		int32_t waiting = 0;

	};

	struct net_peer {

		int32_t slot = -1;
		bool joined = false;
		bool spare [ 3 ] = { };

	};

	struct net_away {

		int32_t slot = -1;
		bool away = false;
		bool spare [ 3 ] = { };

	};

	enum odd_kind : uint32_t {

		ODD_PRESSES = 0,
		ODD_HOLDS = 1,
		ODD_SWAPS = 2

	};

	struct net_odd {

		int32_t slot = -1;
		uint32_t kind = ODD_PRESSES;
		uint32_t action = 0;
		float milliseconds = 0.0f;
		float spread = 0.0f;

	};

	struct guess_answer {

		int32_t guess = 0;
		bool right = false;
		bool spare [ 3 ] = { };

	};

	struct net_sight {

		int32_t team = -1;
		float speed = 8.0f;
		float climb = 5.0f;

	};

	struct net_wall {

		vector3 size;
		vector3 center;

	};

	struct net_ahead {

		float reach = 8.0f;
		vector3 velocity;
		vector3 angular_velocity;
		bool asleep = false;
		bool spare [ 3 ] = { };

	};

	struct net_soft {

		float every = 0.2f;
		float most = 32.0f;
		float close = 0.1f;
		uint32_t spare = 0;

	};

	struct net_lent {

		int32_t slot = -1;
		float speed = 20.0f;

	};

	enum class online_act : int32_t {

		HOST,
		JOIN,
		WATCH,
		LEAVE,
		STEADY,
		METER,
		FETCH,
		SHARE,
		LIST,
		BROWSE,
		SEEK,
		TALK,
		MUTE

	};

	struct match_wish {

		const char* kind = "";
		int32_t players = 2;
		int32_t skill = 0;
		int32_t reach = 100;
		const char* group = nullptr;
		int32_t group_players = 1;
		bool may_host = true;
		const char* level = nullptr;

	};

	struct online_request {

		online_act act = online_act::LEAVE;
		const char* address = nullptr;
		const char* password = nullptr;
		int32_t port = LATHE_ONLINE_PORT;
		bool only_here = false;
		int32_t delay = 0;
		bool shown = false;
		const char* level = nullptr;
		const char* name = nullptr;
		const char* details = nullptr;
		const match_wish* wish = nullptr;
		int32_t slot = -1;

	};

	struct listing {

		const char* code = "";
		const char* name = "";
		const char* details = "";
		const char* level = "";
		int32_t players = 0;
		int32_t most = 0;
		bool locked = false;

	};

}