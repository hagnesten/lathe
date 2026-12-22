#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "net/sessions/server_side/server_side.h"
#include "net/sessions/client_side/client_side.h"

#define LISTENING_TICKS_MOST 4

namespace net {

	struct listen_session {

		server_side server;
		client_side local;
		int64_t next_at = 0;
		bool open = false;

		listen_session ( ) = default;

		listen_session ( const listen_session& ) = delete;

		listen_session& operator = ( const listen_session& ) = delete;

	};

	bool listen_open ( listen_session& of, world::world& served, world::schedule& served_plan, world::world& played, world::schedule& played_plan, const server_settings& serving, const client_settings& joining, const os::net_address& at, int64_t now, stock::text& why );

	int32_t listen_update ( listen_session& of, int64_t now, const input_source& local );

	void listen_close ( listen_session& of, int64_t now );

}