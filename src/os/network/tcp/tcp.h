#pragma once

#include "os/network/sockets/sockets.h"

#define TCP_WAITING_MOST 128

namespace os {

	enum class tcp_state : uint8_t {

		CLOSED,
		LISTENING,
		CONNECTING,
		OPEN

	};

	struct tcp_socket {

		uint64_t handle = 0;
		address_family family = address_family::NONE;
		tcp_state state = tcp_state::CLOSED;

	};

	socket_error tcp_listen ( tcp_socket& out, const net_address& at );

	socket_error tcp_accept ( const tcp_socket& on, tcp_socket& out, net_address& from );

	socket_error tcp_connect ( tcp_socket& out, const net_address& to );

	socket_error tcp_connected ( tcp_socket& on );

	socket_error tcp_send ( const tcp_socket& on, const void* bytes, int32_t size, int32_t& sent );

	socket_error tcp_receive ( const tcp_socket& on, void* into, int32_t room, int32_t& got );

	socket_error tcp_finish ( const tcp_socket& on );

	socket_error tcp_local ( const tcp_socket& of, net_address& out );

	socket_error tcp_remote ( const tcp_socket& of, net_address& out );

	void tcp_close ( tcp_socket& of );

	socket_watch tcp_watch ( const tcp_socket& of, bool read, bool write );

	socket_error tcp_make ( address_family family, uint64_t& out );

	void tcp_drop ( uint64_t handle );

	socket_error tcp_name ( const tcp_socket& of, bool remote, net_address& out );

	socket_error tcp_trouble ( const tcp_socket& of );

}