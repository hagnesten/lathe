#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "sdk/lathe/lathe.h"
#include "input/devices/devices.h"
#include "play/session/session.h"
#include "play/delays/delays.h"
#include "match/hosted/hosted.h"
#include "match/joined/joined.h"
#include "match/metering/metering.h"
#include "match/levels/levels.h"
#include "match/voices/voices.h"
#include "net/sessions/fetching/fetching.h"
#include "net/relay/lobby/lobby.h"

#define ONLINE_HEIR_WAIT 3000000000ll

namespace match {

	struct online_wish {

		bool asked = false;
		lathe::online_act act = lathe::online_act::LEAVE;
		stock::text address;
		stock::text password;
		int32_t port = LATHE_ONLINE_PORT;
		bool only_here = false;
		stock::text level;

	};

	struct online {

		match_game game;
		play::play_state* alone = nullptr;
		void* given = nullptr;
		void ( *dress ) ( void* given, play::play_state& play ) = nullptr;
		bool ( *load ) ( void* given, const stock::text& scene, stock::list < uint8_t >& world, stock::text& why ) = nullptr;
		match_game going;
		net::level_fetch* fetch = nullptr;
		net::level_pack offered;
		stock::list < int32_t > missing;
		bool tried_level = false;
		hosted* served = nullptr;
		joined* player = nullptr;
		joined* before = nullptr;
		join_wish door;
		join_wish next;
		double steady = 0.0;
		voices talk;
		meter measured;
		bool metered = false;
		bool shared = false;
		stock::text code;
		stock::text listed;
		stock::text details;
		bool browsing = false;
		bool seeking = false;
		net::relay_wish sought;
		stock::text sought_level;
		stock::text reserved;
		net::lobby lobby;
		stock::list < lathe::listing > listings;
		int64_t give_up = 0;
		int64_t tried_at = 0;
		bool playing = false;
		lathe::network_end ended = lathe::NETWORK_END_NONE;
		stock::text problem;
		online_wish wish;

		online ( ) = default;

		online ( const online& ) = delete;

		online& operator = ( const online& ) = delete;

		~online ( );

	};

	void online_listen ( online& of, play::play_state& play );

	void online_hear ( void* given, const lathe::online_request& one );

	const char* online_code ( void* given );

	bool online_speaking ( void* given, int32_t slot );

	int32_t online_listings ( void* given, const lathe::listing** out );

	void online_seek ( online& of, const lathe::match_wish& wish );

	void online_lobby ( online& of, int64_t now );

	void online_lobby_open ( online& of, bool seeking, int64_t now );

	void online_matched ( online& of );

	void online_share ( online& of, int64_t now );

	bool online_host ( online& of, const os::net_address& at, int64_t now );

	bool online_join ( online& of, const join_wish& wish, int64_t now );

	bool online_level ( online& of, const net::level_pack& level );

	bool online_offered ( online& of, int64_t now );

	void online_fetch ( online& of, int64_t now );

	void online_fetching ( online& of, int64_t now );

	bool online_connect ( online& of, int64_t now );

	bool online_return ( online& of, lathe::network_end why, int64_t now );

	void online_wait ( online& of, int64_t now );

	bool online_take_over ( online& of, bool left, int64_t now );

	void online_leave ( online& of, lathe::network_end why, int64_t now );

	void online_update ( online& of, int64_t now, const input::device_frame* held );

	void online_grant ( online& of, int64_t now );

	bool online_over ( const online& of, lathe::network_end& why );

	void online_tell ( online& of );

	play::play_state& online_shown ( online& of );

	const world::smoothing* online_smooth ( online& of );

	int64_t online_unread ( const online& of, int64_t now );

	void online_presses ( const online& of, play::delay_watch& presses, int64_t began, int64_t ended );

	bool online_view_begin ( online& of, const input::device_frame& held, int64_t now );

	void online_view_end ( online& of, bool ahead );

	void online_drop ( online& of, int64_t now );

	lathe::network_end online_end_of ( net::link_end why );

}