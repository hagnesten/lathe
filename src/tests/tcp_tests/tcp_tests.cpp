#include "tests/tcp_tests/tcp_tests.h"
#include "os/time/clock/clock.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

tests::tcp_pair::~tcp_pair ( ) {

	os::tcp_close ( client );
	os::tcp_close ( server );
	os::tcp_close ( listener );

}

os::socket_error tests::tcp_settle ( os::tcp_socket& on ) {

	int64_t deadline = os::clock_now ( ) + TCP_TESTS_PATIENCE;

	for ( ;; ) {

		os::socket_error said = os::tcp_connected ( on );
		int64_t left = deadline - os::clock_now ( );

		if ( said != os::socket_error::EMPTY || left <= 0 )
			return said;

		os::socket_watch watch = os::tcp_watch ( on, false, true );

		os::sockets_wait ( &watch, 1, left );

	}

}

os::socket_error tests::tcp_read_within ( const os::tcp_socket& on, void* into, int32_t room, int32_t& got ) {

	int64_t deadline = os::clock_now ( ) + TCP_TESTS_PATIENCE;

	for ( ;; ) {

		os::socket_error said = os::tcp_receive ( on, into, room, got );
		int64_t left = deadline - os::clock_now ( );

		if ( said != os::socket_error::EMPTY || left <= 0 )
			return said;

		os::socket_watch watch = os::tcp_watch ( on, true, false );

		os::sockets_wait ( &watch, 1, left );

	}

}

bool tests::tcp_pair_open ( check& report, os::address_family family, tcp_pair& out ) {

	os::socket_error first = os::tcp_listen ( out.listener, os::address_loopback ( family, 0 ) );

	if ( family == os::address_family::V6 && ( first == os::socket_error::BAD_ADDRESS || first == os::socket_error::FAILED ) ) {

		report.skip ( "this machine has no IPv6 loopback" );

		return false;

	}

	if ( !report.expect ( first == os::socket_error::NONE && os::tcp_local ( out.listener, out.at ) == os::socket_error::NONE && out.at.port != 0, "a listener opens on a free loopback port" ) )
		return false;

	if ( !report.expect ( os::tcp_accept ( out.listener, out.server, out.from ) == os::socket_error::EMPTY, "nobody is waiting at first" ) )
		return false;

	if ( !report.expect ( os::tcp_connect ( out.client, out.at ) == os::socket_error::NONE && tcp_settle ( out.client ) == os::socket_error::NONE, "a client connects" ) )
		return false;

	os::socket_watch watch = os::tcp_watch ( out.listener, true, false );

	report.expect ( os::sockets_wait ( &watch, 1, TCP_TESTS_PATIENCE ) == 1 && watch.can_read, "the listener is ready to take it" );

	return report.expect ( os::tcp_accept ( out.listener, out.server, out.from ) == os::socket_error::NONE && out.server.state == os::tcp_state::OPEN, "and does" );

}

uint8_t tests::tcp_pattern ( int32_t at, int32_t way ) {

	return static_cast < uint8_t > ( ( at * 7 + way * 91 ) ^ ( at >> 8 ) ^ ( at >> 16 ) );

}

void tests::tcp_talks_both_ways_on_loopback ( check& report ) {

	tcp_pair pair;

	if ( !tcp_pair_open ( report, os::address_family::V4, pair ) )
		return;

	uint8_t room [ 64 ];
	int32_t got = 0;
	int32_t sent = 0;
	os::net_address one;
	os::net_address two;

	os::tcp_local ( pair.client, one );
	os::tcp_remote ( pair.server, two );
	report.expect ( os::address_same ( one, pair.from ) && os::address_same ( two, pair.from ), "the server knows the client's address" );
	os::tcp_remote ( pair.client, one );
	report.expect ( os::address_same ( one, pair.at ), "and the client the server's" );
	report.expect ( os::tcp_receive ( pair.client, room, 64, got ) == os::socket_error::EMPTY && got == 0, "an idle connection has nothing to read" );
	report.expect ( os::tcp_send ( pair.client, "hello lathe", 11, sent ) == os::socket_error::NONE && sent == 11, "the client sends" );
	report.expect ( tcp_read_within ( pair.server, room, 5, got ) == os::socket_error::NONE && got == 5 && stock::bytes_equal ( room, "hello", 5 ), "the server reads as much as it has room for" );
	report.expect ( tcp_read_within ( pair.server, room, 64, got ) == os::socket_error::NONE && got == 6 && stock::bytes_equal ( room, " lathe", 6 ), "and the rest after it" );
	report.expect ( os::tcp_send ( pair.server, "back", 4, sent ) == os::socket_error::NONE && tcp_read_within ( pair.client, room, 64, got ) == os::socket_error::NONE && got == 4 && stock::bytes_equal ( room, "back", 4 ), "and answers" );
	report.expect ( os::tcp_send ( pair.client, "", 0, sent ) == os::socket_error::NONE && sent == 0, "sending nothing does nothing" );
	report.expect ( os::tcp_receive ( pair.client, room, 0, got ) == os::socket_error::NO_ROOM, "reading into no room is told apart from the end" );
	report.expect ( os::tcp_send ( pair.listener, "x", 1, sent ) == os::socket_error::CLOSED && os::tcp_accept ( pair.client, pair.server, one ) == os::socket_error::CLOSED, "a listener does not talk and a connection does not listen" );

}

void tests::tcp_talks_on_ipv6_loopback ( check& report ) {

	tcp_pair pair;

	if ( !tcp_pair_open ( report, os::address_family::V6, pair ) )
		return;

	uint8_t room [ 16 ];
	int32_t got = 0;
	int32_t sent = 0;

	report.expect ( pair.from.family == os::address_family::V6 && os::address_is_loopback ( pair.from ), "the client comes from ::1" );
	report.expect ( os::tcp_send ( pair.client, "six", 3, sent ) == os::socket_error::NONE && tcp_read_within ( pair.server, room, 16, got ) == os::socket_error::NONE && got == 3 && stock::bytes_equal ( room, "six", 3 ), "and is heard" );

}

void tests::tcp_carries_long_streams_both_ways_at_once ( check& report ) {

	tcp_pair pair;

	if ( !tcp_pair_open ( report, os::address_family::V4, pair ) )
		return;

	uint8_t* piece = static_cast < uint8_t* > ( stock::allocate ( TCP_TESTS_PIECE, stock::memory_tag::TESTS ) );
	const os::tcp_socket* ends [ 2 ] = { &pair.client, &pair.server };
	int32_t sent [ 2 ] = { 0, 0 };
	int32_t read [ 2 ] = { 0, 0 };
	bool intact = true;
	bool filled = false;
	bool fine = true;
	int64_t deadline = os::clock_now ( ) + TCP_TESTS_PATIENCE * 4;

	while ( fine && ( read [ 0 ] < TCP_TESTS_STREAM || read [ 1 ] < TCP_TESTS_STREAM ) && os::clock_now ( ) < deadline ) {

		os::socket_watch watches [ 2 ];

		for ( int32_t i = 0; i < 2; i++ )
			watches [ i ] = os::tcp_watch ( *ends [ i ], filled && read [ 1 - i ] < TCP_TESTS_STREAM, sent [ i ] < TCP_TESTS_STREAM );

		os::sockets_wait ( watches, 2, filled ? 1000000000ll : 0 );

		for ( int32_t i = 0; i < 2; i++ ) {

			while ( watches [ i ].can_write && sent [ i ] < TCP_TESTS_STREAM ) {

				int32_t size = TCP_TESTS_STREAM - sent [ i ] < TCP_TESTS_PIECE ? TCP_TESTS_STREAM - sent [ i ] : TCP_TESTS_PIECE;
				int32_t took = 0;

				for ( int32_t b = 0; b < size; b++ )
					piece [ b ] = tcp_pattern ( sent [ i ] + b, i );

				os::socket_error said = os::tcp_send ( *ends [ i ], piece, size, took );

				sent [ i ] += took;

				if ( said == os::socket_error::NO_ROOM )
					filled = true;
				else
					fine = fine && said == os::socket_error::NONE;

				if ( said != os::socket_error::NONE )
					break;

			}

			while ( watches [ i ].can_read ) {

				int32_t got = 0;
				os::socket_error said = os::tcp_receive ( *ends [ i ], piece, TCP_TESTS_PIECE, got );

				if ( said != os::socket_error::NONE ) {

					fine = fine && said == os::socket_error::EMPTY;

					break;

				}

				for ( int32_t b = 0; b < got; b++ )
					intact = intact && piece [ b ] == tcp_pattern ( read [ 1 - i ] + b, 1 - i );

				read [ 1 - i ] += got;

			}

		}

		filled = filled || ( sent [ 0 ] == TCP_TESTS_STREAM && sent [ 1 ] == TCP_TESTS_STREAM );

	}

	report.expect ( fine, "no call failed" );
	report.expect ( read [ 0 ] == TCP_TESTS_STREAM && read [ 1 ] == TCP_TESTS_STREAM, "six million bytes arrive each way" );
	report.expect ( intact, "in order and unchanged" );
	stock::release ( piece );

}

void tests::tcp_ends_one_way_at_a_time ( check& report ) {

	tcp_pair pair;

	if ( !tcp_pair_open ( report, os::address_family::V4, pair ) )
		return;

	uint8_t room [ 64 ];
	int32_t got = 0;
	int32_t sent = 0;

	os::tcp_send ( pair.client, "last words", 10, sent );
	report.expect ( os::tcp_finish ( pair.client ) == os::socket_error::NONE, "a client says it is done sending" );
	report.expect ( tcp_read_within ( pair.server, room, 64, got ) == os::socket_error::NONE && got == 10, "what it sent before still arrives" );
	report.expect ( tcp_read_within ( pair.server, room, 64, got ) == os::socket_error::ENDED && got == 0, "and then the end" );
	report.expect ( os::tcp_send ( pair.server, "goodbye", 7, sent ) == os::socket_error::NONE && tcp_read_within ( pair.client, room, 64, got ) == os::socket_error::NONE && got == 7, "the other way stays open" );
	report.expect ( os::tcp_send ( pair.client, "x", 1, sent ) != os::socket_error::NONE && sent == 0, "but the client can send no more" );
	os::tcp_close ( pair.server );
	report.expect ( tcp_read_within ( pair.client, room, 64, got ) == os::socket_error::ENDED, "until the server closes" );
	os::tcp_close ( pair.client );
	report.expect ( pair.client.state == os::tcp_state::CLOSED && os::tcp_receive ( pair.client, room, 64, got ) == os::socket_error::CLOSED, "a closed socket reads nothing" );

}

void tests::tcp_tells_a_refused_connection ( check& report ) {

	os::tcp_socket gone;
	os::tcp_socket client;
	os::net_address at;

	if ( !report.expect ( os::tcp_listen ( gone, os::address_loopback ( os::address_family::V4, 0 ) ) == os::socket_error::NONE, "a listener opens" ) )
		return;

	os::tcp_local ( gone, at );
	os::tcp_close ( gone );

	os::socket_error said = os::tcp_connect ( client, at );

	if ( said == os::socket_error::NONE )
		said = tcp_settle ( client );

	report.same ( os::socket_error_name ( said ), "connection refused", "connecting where nobody listens is refused" );
	report.expect ( client.state == os::tcp_state::CLOSED && client.handle == 0 && os::tcp_connected ( client ) == os::socket_error::CLOSED, "and leaves nothing open" );
	report.expect ( os::tcp_connect ( client, os::net_address ( ) ) == os::socket_error::BAD_ADDRESS && os::tcp_listen ( gone, os::net_address ( ) ) == os::socket_error::BAD_ADDRESS, "no address is not an address" );

}

void tests::tcp_tells_a_broken_connection ( check& report ) {

	tcp_pair pair;

	if ( !tcp_pair_open ( report, os::address_family::V4, pair ) )
		return;

	uint8_t room [ 16 ];
	int32_t got = 0;
	int32_t sent = 0;
	os::socket_watch watch = os::tcp_watch ( pair.server, true, false );

	os::tcp_send ( pair.client, "never read", 10, sent );
	report.expect ( os::sockets_wait ( &watch, 1, TCP_TESTS_PATIENCE ) == 1, "bytes reach the server" );
	os::tcp_close ( pair.server );
	report.same ( os::socket_error_name ( tcp_read_within ( pair.client, room, 16, got ) ), "connection broken", "closing over unread bytes breaks the connection, which is not the same as ending it" );

}

void tests::tcp_ports_are_held_and_given_back ( check& report ) {

	tcp_pair pair;

	if ( !tcp_pair_open ( report, os::address_family::V4, pair ) )
		return;

	os::tcp_socket second;
	uint8_t room [ 16 ];
	int32_t got = 0;

	report.expect ( os::tcp_listen ( second, pair.at ) == os::socket_error::IN_USE && second.handle == 0, "a port someone listens on is taken" );
	os::tcp_close ( pair.listener );
	os::tcp_close ( pair.server );
	report.expect ( tcp_read_within ( pair.client, room, 16, got ) == os::socket_error::ENDED, "the server closes first" );
	os::tcp_close ( pair.client );
	report.expect ( os::tcp_listen ( second, pair.at ) == os::socket_error::NONE, "and can listen on its port again at once" );
	os::tcp_close ( second );

}

void tests::sockets_wait_for_both_kinds_at_once ( check& report ) {

	tcp_pair pair;
	os::udp_socket mail;
	os::net_address mail_at;

	if ( !tcp_pair_open ( report, os::address_family::V4, pair ) )
		return;

	if ( !report.expect ( os::udp_open ( mail, os::address_loopback ( os::address_family::V4, 0 ) ) == os::socket_error::NONE && os::udp_local ( mail, mail_at ) == os::socket_error::NONE, "a datagram socket opens beside the connection" ) )
		return;

	os::socket_watch list [ 4 ] = { os::udp_watch ( mail ), os::tcp_watch ( pair.server, true, false ), os::tcp_watch ( pair.client, true, true ), os::socket_watch ( ) };
	int32_t sent = 0;

	report.expect ( os::sockets_wait ( list, 4, 0 ) == 1 && list [ 2 ].can_write && !list [ 2 ].can_read && !list [ 0 ].can_read && !list [ 1 ].can_read, "only the end asked about writing is ready" );
	list [ 2 ] = os::tcp_watch ( pair.client, true, false );

	int64_t start = os::clock_now ( );

	report.same ( os::sockets_wait ( list, 4, 30000000ll ), 0, "an idle list waits out its limit" );
	report.expect ( os::clock_now ( ) - start >= 20000000ll, "and not less" );
	os::udp_send ( mail, mail_at, "post", 4 );
	report.expect ( os::sockets_wait ( list, 4, TCP_TESTS_PATIENCE ) == 1 && list [ 0 ].can_read && !list [ 1 ].can_read, "a datagram wakes it" );
	os::tcp_send ( pair.client, "call", 4, sent );
	list [ 0 ].read = false;
	report.expect ( os::sockets_wait ( list, 4, TCP_TESTS_PATIENCE ) == 1 && list [ 1 ].can_read && !list [ 0 ].can_read, "and so does the connection" );
	report.expect ( os::sockets_wait ( list, SOCKETS_WAIT_MOST + 1, 0 ) == -1, "a list too long is refused" );
	os::udp_close ( mail );

}

void tests::tcp_tests ( suite& into ) {

	into.add ( "tcp_talks_both_ways_on_loopback", tcp_talks_both_ways_on_loopback );
	into.add ( "tcp_talks_on_ipv6_loopback", tcp_talks_on_ipv6_loopback );
	into.add ( "tcp_carries_long_streams_both_ways_at_once", tcp_carries_long_streams_both_ways_at_once );
	into.add ( "tcp_ends_one_way_at_a_time", tcp_ends_one_way_at_a_time );
	into.add ( "tcp_tells_a_refused_connection", tcp_tells_a_refused_connection );
	into.add ( "tcp_tells_a_broken_connection", tcp_tells_a_broken_connection );
	into.add ( "tcp_ports_are_held_and_given_back", tcp_ports_are_held_and_given_back );
	into.add ( "sockets_wait_for_both_kinds_at_once", sockets_wait_for_both_kinds_at_once );

}