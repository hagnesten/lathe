#pragma once

#include "tests/suite/suite.h"
#include "os/network/sockets/sockets.h"

namespace tests {

	struct socket_pair {

		os::udp_socket one;
		os::udp_socket two;
		os::net_address one_at;
		os::net_address two_at;

		socket_pair ( ) = default;

		socket_pair ( const socket_pair& ) = delete;

		socket_pair& operator = ( const socket_pair& ) = delete;

		~socket_pair ( );

	};

	bool sockets_pair_open ( check& report, os::address_family family, socket_pair& out );

	bool sockets_receive_within ( os::udp_socket& on, uint8_t* into, int32_t& got, os::net_address& from, int64_t nanoseconds );

	void addresses_read_and_write_v4 ( check& report );

	void addresses_read_and_write_v6_in_short_form ( check& report );

	void addresses_refuse_malformed_text ( check& report );

	void udp_sends_and_receives_on_loopback ( check& report );

	void udp_sends_and_receives_on_ipv6_loopback ( check& report );

	void udp_carries_many_packets ( check& report );

	void udp_carries_the_largest_datagram ( check& report );

	void udp_survives_sending_to_a_closed_port ( check& report );

	void udp_wait_keeps_its_time_limit ( check& report );

	void udp_wait_finds_the_ready_socket ( check& report );

	void sockets_tests ( suite& into );

}