#pragma once

#include "stock/essentials/integers/integers.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "jobs/pool/pool.h"
#include "net/peers/frames/frames.h"
#include "net/replication/catalog/catalog.h"
#include "net/sessions/habits/habits.h"

#define TICKING_BEHIND_LEAST 4
#define TICKING_BEHIND_SECONDS 0.1

namespace net {

	struct network_facts {

		int32_t slot = -1;
		uint32_t role = TYPES_NET_OFFLINE;
		int64_t server_tick = 0;
		float rtt = 0.0f;
		float delay = 0.0f;
		int32_t clients = 0;
		uint32_t corrections = 0;
		uint32_t guesses = 0;
		uint32_t wrong_guesses = 0;
		bool joining = false;
		bool watching = false;
		uint32_t ended = 0;
		int64_t level_files = 0;
		int64_t level_bytes = 0;
		int64_t level_got = 0;
		uint32_t lobby = 0;
		int32_t waiting = 0;

	};

	double ticking_step ( const world::world& in );

	int32_t ticking_behind ( double interval );

	void ticking_input ( world::world& in, const lathe::input& given );

	void ticking_flow ( world::world& in, const lathe::flow& told );

	bool ticking_run ( world::world& in, world::schedule& plan, jobs::pool* on, int64_t number, const net_catalog* catalog, const lathe::flow* told = nullptr, stock::list < peer_command >* asked = nullptr );

	void ticking_deliver ( world::world& in, const stock::list < int32_t >& carried, const stock::list < stock::list < uint8_t > >& held );

	void ticking_network ( world::world& in, const network_facts& facts );

	void ticking_tell ( world::world& in, int32_t type, int32_t slot, bool value );

	void ticking_odd ( world::world& in, const odd_timing& found );

}