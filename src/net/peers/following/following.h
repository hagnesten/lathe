#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/links/smoothing/smoothing.h"
#include "world/snapshots/snapshots.h"
#include "net/peers/frames/frames.h"
#include "net/peers/ordering/ordering.h"
#include "net/peers/worlds/worlds.h"

#define FOLLOWING_AT_ONCE 64
#define FOLLOWING_TICKS_MOST 32
#define FOLLOWING_PASSED "not known, as the tick it happened on had passed"

namespace net {

	struct client_side;

	struct peer_early {

		int64_t tick = -1;
		lathe::input given;

	};

	struct peer_state {

		int64_t tick = -1;
		world::snapshot kept;

	};

	struct peer_follow {

		bool on = false;
		bool loaded = false;
		bool running = false;
		int32_t delay = 0;
		int32_t guesses = 0;
		int64_t known = 0;
		int64_t checked = 0;
		int64_t ran = 0;
		stock::list < peer_frame > sure;
		stock::list < peer_frame > used;
		stock::list < peer_state > states;
		stock::list < peer_early > early [ FRAMES_PLAYERS_MOST ];
		stock::list < peer_command > asked;
		peer_proof proof;
		peer_world offered;
		world::smoothing* drawn = nullptr;
		int64_t rerun_ticks = 0;
		int64_t waits = 0;
		int64_t reloads = 0;
		stock::text differs;

	};

	void following_start ( peer_follow& of, int32_t delay, int32_t guesses );

	void following_news ( client_side& of, stock::pack_reader& in );

	void following_world ( client_side& of, stock::pack_reader& in );

	void following_load ( client_side& of );

	int64_t following_check ( peer_follow& of );

	bool following_run ( client_side& of );

	void following_frame ( const client_side& of, int64_t tick, peer_frame& out );

	void following_prove ( client_side& of );

	void following_collect ( client_side& of );

	void following_ask ( client_side& of, stock::list < peer_command >& asked );

	void following_send ( client_side& of );

}