#include "net/sessions/listening/listening.h"

bool net::listen_open ( listen_session& of, world::world& served, world::schedule& served_plan, world::world& played, world::schedule& played_plan, const server_settings& serving, const client_settings& joining, const os::net_address& at, int64_t now, stock::text& why ) {

	of.open = false;

	if ( !server_side_open ( of.server, served, served_plan, serving, &at, nullptr, why ) )
		return false;

	os::net_address here = endpoint_address ( of.server.link );

	if ( os::address_is_every ( here ) )
		here = os::address_loopback ( here.family, here.port );

	if ( !client_side_open ( of.local, played, played_plan, joining, here, nullptr, now, why ) ) {

		server_side_close ( of.server, now );

		return false;

	}

	of.next_at = now;
	of.open = true;

	return true;

}

int32_t net::listen_update ( listen_session& of, int64_t now, const input_source& local ) {

	if ( !of.open )
		return 0;

	int64_t step = static_cast < int64_t > ( of.server.step * 1.0e9 );
	int32_t ran = 0;

	while ( now >= of.next_at && ran < LISTENING_TICKS_MOST ) {

		server_side_tick ( of.server, now );
		of.next_at += step > 0 ? step : 1;
		ran++;

	}

	if ( now - of.next_at > step * LISTENING_TICKS_MOST )
		of.next_at = now;

	client_side_update ( of.local, now, local );

	return ran;

}

void net::listen_close ( listen_session& of, int64_t now ) {

	if ( !of.open )
		return;

	client_side_close ( of.local, now );
	server_side_close ( of.server, now );
	of.open = false;

}