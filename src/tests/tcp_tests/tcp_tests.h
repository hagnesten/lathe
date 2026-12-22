#pragma once

#include "tests/suite/suite.h"
#include "os/network/tcp/tcp.h"

#define TCP_TESTS_PATIENCE 15000000000ll
#define TCP_TESTS_STREAM 6000000
#define TCP_TESTS_PIECE 70000

namespace tests {

	struct tcp_pair {

		os::tcp_socket listener;
		os::tcp_socket client;
		os::tcp_socket server;
		os::net_address at;
		os::net_address from;

		tcp_pair ( ) = default;

		tcp_pair ( const tcp_pair& ) = delete;

		tcp_pair& operator = ( const tcp_pair& ) = delete;

		~tcp_pair ( );

	};

	bool tcp_pair_open ( check& report, os::address_family family, tcp_pair& out );

	os::socket_error tcp_settle ( os::tcp_socket& on );

	os::socket_error tcp_read_within ( const os::tcp_socket& on, void* into, int32_t room, int32_t& got );

	uint8_t tcp_pattern ( int32_t at, int32_t way );

	void tcp_talks_both_ways_on_loopback ( check& report );

	void tcp_talks_on_ipv6_loopback ( check& report );

	void tcp_carries_long_streams_both_ways_at_once ( check& report );

	void tcp_ends_one_way_at_a_time ( check& report );

	void tcp_tells_a_refused_connection ( check& report );

	void tcp_tells_a_broken_connection ( check& report );

	void tcp_ports_are_held_and_given_back ( check& report );

	void sockets_wait_for_both_kinds_at_once ( check& report );

	void tcp_tests ( suite& into );

}