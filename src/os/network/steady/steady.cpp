#include "os/network/steady/steady.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"

os::socket_error os::steady_wait ( const tcp_socket& on, bool read, int64_t deadline, const stock::atomic < int32_t >* stop ) {

	int64_t left = deadline - clock_now ( );

	if ( stop && stop->load ( ) != 0 )
		return socket_error::CLOSED;

	if ( left <= 0 )
		return socket_error::TIMED_OUT;

	socket_watch watch = tcp_watch ( on, read, !read );

	sockets_wait ( &watch, 1, stop ? stock::min ( left, STEADY_LOOK ) : left );

	return socket_error::NONE;

}

os::socket_error os::steady_connect ( tcp_socket& on, const net_address& to, int64_t patience, const stock::atomic < int32_t >* stop ) {

	int64_t deadline = clock_now ( ) + patience;
	socket_error said = tcp_connect ( on, to );

	if ( said == socket_error::NONE )
		said = tcp_connected ( on );

	while ( said == socket_error::EMPTY ) {

		socket_error waited = steady_wait ( on, false, deadline, stop );

		said = waited == socket_error::NONE ? tcp_connected ( on ) : waited;

	}

	if ( said != socket_error::NONE )
		tcp_close ( on );

	return said;

}

os::socket_error os::steady_send ( const tcp_socket& on, const void* bytes, int32_t size, int64_t patience, const stock::atomic < int32_t >* stop ) {

	int64_t deadline = clock_now ( ) + patience;

	for ( int32_t at = 0; at < size; ) {

		int32_t sent = 0;
		socket_error said = tcp_send ( on, static_cast < const uint8_t* > ( bytes ) + at, size - at, sent );

		at += sent;

		if ( sent > 0 ) {

			deadline = clock_now ( ) + patience;

			continue;

		}

		if ( said == socket_error::NONE || said == socket_error::NO_ROOM )
			said = steady_wait ( on, false, deadline, stop );

		if ( said != socket_error::NONE )
			return said;

	}

	return socket_error::NONE;

}

os::socket_error os::steady_receive ( const tcp_socket& on, void* into, int32_t room, int32_t& got, int64_t patience, const stock::atomic < int32_t >* stop ) {

	int64_t deadline = clock_now ( ) + patience;

	for ( ;; ) {

		socket_error said = tcp_receive ( on, into, room, got );

		if ( said != socket_error::EMPTY )
			return said;

		said = steady_wait ( on, true, deadline, stop );

		if ( said != socket_error::NONE )
			return said;

	}

}

os::socket_error os::steady_receive_all ( const tcp_socket& on, void* into, int32_t size, int64_t patience, const stock::atomic < int32_t >* stop ) {

	for ( int32_t at = 0; at < size; ) {

		int32_t got = 0;
		socket_error said = steady_receive ( on, static_cast < uint8_t* > ( into ) + at, size - at, got, patience, stop );

		if ( said != socket_error::NONE )
			return said;

		at += got;

	}

	return socket_error::NONE;

}