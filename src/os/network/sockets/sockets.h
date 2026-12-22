#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "os/network/addresses/addresses.h"

#define SOCKETS_DATAGRAM_MOST 65507
#define SOCKETS_ROOM 65536
#define SOCKETS_BUFFER_BYTES 1048576
#define SOCKETS_WAIT_MOST 64
#define SOCKETS_FOREVER -1
#define SOCKETS_UNSTARTED 0
#define SOCKETS_STARTING 1
#define SOCKETS_READY 2
#define SOCKETS_BROKEN 3

namespace os {

	enum class socket_error : uint8_t {

		NONE,
		EMPTY,
		TOO_BIG,
		IN_USE,
		NOT_ALLOWED,
		UNREACHABLE,
		BAD_ADDRESS,
		NO_ROOM,
		CLOSED,
		REFUSED,
		RESET,
		ENDED,
		TIMED_OUT,
		FAILED

	};

	struct udp_socket {

		uint64_t handle = 0;
		address_family family = address_family::NONE;

	};

	struct socket_watch {

		uint64_t handle = 0;
		bool read = false;
		bool write = false;
		bool can_read = false;
		bool can_write = false;

	};

	struct sockets_state {

		stock::atomic < int32_t > started;

	};

	extern sockets_state sockets_now;

	bool sockets_start ( );

	int32_t sockets_wait ( socket_watch* list, int32_t count, int64_t nanoseconds );

	socket_error udp_open ( udp_socket& out, const net_address& at );

	socket_error udp_send ( udp_socket& on, const net_address& to, const void* bytes, int32_t size );

	socket_error udp_receive ( udp_socket& on, void* into, int32_t room, int32_t& got, net_address& from );

	socket_watch udp_watch ( const udp_socket& of );

	int32_t udp_wait ( udp_socket* const* sockets, int32_t count, int64_t nanoseconds, bool* ready );

	socket_error udp_local ( const udp_socket& of, net_address& out );

	void udp_close ( udp_socket& of );

	bool udp_is_open ( const udp_socket& of );

	const char* socket_error_name ( socket_error error );

	int32_t socket_address_write ( const net_address& from, uint8_t* out, bool windows );

	bool socket_address_read ( const uint8_t* from, int32_t size, net_address& out, bool windows );

	socket_error socket_error_from ( int32_t code, bool windows );

}