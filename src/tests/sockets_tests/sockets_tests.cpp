#include "tests/sockets_tests/sockets_tests.h"
#include "os/time/clock/clock.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

tests::socket_pair::~socket_pair ( ) {

	os::udp_close ( one );
	os::udp_close ( two );

}

bool tests::sockets_pair_open ( check& report, os::address_family family, socket_pair& out ) {

	os::socket_error first = os::udp_open ( out.one, os::address_loopback ( family, 0 ) );

	if ( family == os::address_family::V6 && ( first == os::socket_error::BAD_ADDRESS || first == os::socket_error::FAILED ) ) {

		report.skip ( "this machine has no IPv6 loopback" );

		return false;

	}

	if ( !report.expect ( first == os::socket_error::NONE, "a socket opens on loopback" ) )
		return false;

	if ( !report.expect ( os::udp_open ( out.two, os::address_loopback ( family, 0 ) ) == os::socket_error::NONE, "a second socket opens on loopback" ) )
		return false;

	report.expect ( os::udp_local ( out.one, out.one_at ) == os::socket_error::NONE && os::udp_local ( out.two, out.two_at ) == os::socket_error::NONE, "both sockets know where they are" );

	return out.one_at.port != 0 && out.two_at.port != 0;

}

bool tests::sockets_receive_within ( os::udp_socket& on, uint8_t* into, int32_t& got, os::net_address& from, int64_t nanoseconds ) {

	int64_t deadline = os::clock_now ( ) + nanoseconds;
	os::udp_socket* list [ 1 ] = { &on };
	bool ready [ 1 ] = { false };

	for ( ;; ) {

		if ( os::udp_receive ( on, into, SOCKETS_ROOM, got, from ) == os::socket_error::NONE )
			return true;

		int64_t left = deadline - os::clock_now ( );

		if ( left <= 0 )
			return false;

		os::udp_wait ( list, 1, left, ready );

	}

}

void tests::addresses_read_and_write_v4 ( check& report ) {

	os::net_address read;

	report.expect ( os::address_parse ( "127.0.0.1:27015", read ) && read.family == os::address_family::V4 && read.port == 27015 && read.bytes [ 0 ] == 127 && read.bytes [ 3 ] == 1, "a loopback address with a port reads" );
	report.same ( os::address_print ( read ), "127.0.0.1:27015", "and prints back the same" );
	report.expect ( os::address_parse ( "10.20.30.40", read ) && read.port == 0 && read.bytes [ 1 ] == 20, "an address without a port reads with port 0" );
	report.same ( os::address_print ( read ), "10.20.30.40:0", "and prints its port" );
	report.expect ( os::address_parse ( "255.255.255.255:65535", read ) && read.port == 65535 && read.bytes [ 2 ] == 255, "the highest address and port read" );
	report.expect ( os::address_is_loopback ( os::address_loopback ( os::address_family::V4, 5 ) ) && !os::address_is_loopback ( read ), "loopback is told apart" );
	report.expect ( os::address_is_every ( os::address_every ( os::address_family::V4, 0 ) ) && !os::address_is_every ( read ), "so is every interface" );

	os::net_address other;

	os::address_parse ( "255.255.255.255:65535", other );
	report.expect ( os::address_same ( read, other ) && os::address_hash ( read ) == os::address_hash ( other ), "equal addresses match and hash alike" );
	other.port = 65534;
	report.expect ( !os::address_same ( read, other ) && os::address_hash ( read ) != os::address_hash ( other ), "a different port is a different address" );

}

void tests::addresses_read_and_write_v6_in_short_form ( check& report ) {

	const char* pairs [ ] [ 2 ] = {

		{ "[::1]:27015", "[::1]:27015" },
		{ "::1", "[::1]:0" },
		{ "::", "[::]:0" },
		{ "[2001:0db8:0000:0000:0000:0000:0000:0001]:80", "[2001:db8::1]:80" },
		{ "2001:db8:0:0:1:0:0:1", "[2001:db8::1:0:0:1]:0" },
		{ "2001:db8:0:1:1:1:1:1", "[2001:db8:0:1:1:1:1:1]:0" },
		{ "2001:DB8::AbCd", "[2001:db8::abcd]:0" },
		{ "1::", "[1::]:0" },
		{ "1:0:0:2:0:0:0:3", "[1:0:0:2::3]:0" },
		{ "[::ffff:192.0.2.1]:9", "[::ffff:192.0.2.1]:9" },
		{ "[fe80::1%3]:5", "[fe80::1%3]:5" },
		{ "64:ff9b::192.0.2.33", "[64:ff9b::c000:221]:0" }

	};

	for ( const auto& pair : pairs ) {

		os::net_address read;
		bool fine = os::address_parse ( pair [ 0 ], read ) && read.family == os::address_family::V6;
		stock::text printed = fine ? os::address_print ( read ) : stock::text ( "not read" );

		report.expect ( fine && printed == pair [ 1 ], stock::text ( stock::writer ( ).add ( pair [ 0 ] ).add ( " prints as " ).add ( pair [ 1 ] ).add ( ", got " ).add ( printed ).get ( ) ).get ( ) );

	}

	os::net_address loop;

	os::address_parse ( "[::1]:7", loop );
	report.expect ( os::address_is_loopback ( loop ) && loop.port == 7, "::1 is loopback" );

}

void tests::addresses_refuse_malformed_text ( check& report ) {

	const char* bad [ ] = {

		"", "1.2.3", "1.2.3.4.5", "256.0.0.1", "01.2.3.4", "1.2.3.4:", "1.2.3.4:65536", "1.2.3.4:080", "1.2.3.4:x",
		":1", "1:::2", "1::2::3", "12345::", "1:2:3:4:5:6:7:8:9", "::1:2:3:4:5:6:7:8", "1:2:3:4:5:6:7", "[::1", "[::1]x",
		"[::1]:", "::g", "1:", "1.2.3.4%1", "[fe80::1%]:1", "::ffff:1.2.3", "[1.2.3.4]:5x", "1.2.3.4.:5"

	};

	for ( const char* one : bad ) {

		os::net_address read;

		report.expect ( !os::address_parse ( one, read ) && read.family == os::address_family::NONE, stock::text ( stock::writer ( ).add ( "refuses \"" ).add ( one ).letter ( '"' ).get ( ) ).get ( ) );

	}

}

void tests::udp_sends_and_receives_on_loopback ( check& report ) {

	socket_pair pair;

	if ( !sockets_pair_open ( report, os::address_family::V4, pair ) )
		return;

	report.expect ( os::address_is_loopback ( pair.one_at ) && pair.one_at.port != pair.two_at.port, "the system picked two loopback ports" );

	uint8_t* room = static_cast < uint8_t* > ( stock::allocate ( SOCKETS_ROOM, stock::memory_tag::TESTS ) );
	int32_t got = 0;
	os::net_address from;

	report.expect ( os::udp_receive ( pair.two, room, SOCKETS_ROOM, got, from ) == os::socket_error::EMPTY && got == 0, "an idle socket has nothing to read" );
	report.expect ( os::udp_send ( pair.one, pair.two_at, "hello lathe", 11 ) == os::socket_error::NONE, "a datagram is sent" );
	report.expect ( sockets_receive_within ( pair.two, room, got, from, 2000000000ll ) && got == 11 && stock::bytes_equal ( room, "hello lathe", 11 ), "and arrives whole" );
	report.expect ( os::address_same ( from, pair.one_at ), "from the sender's address" );
	report.expect ( os::udp_send ( pair.two, from, "back", 4 ) == os::socket_error::NONE && sockets_receive_within ( pair.one, room, got, from, 2000000000ll ) && got == 4 && os::address_same ( from, pair.two_at ), "and the answer goes back the same way" );
	report.expect ( os::udp_send ( pair.one, pair.two_at, "", 0 ) == os::socket_error::NONE && sockets_receive_within ( pair.two, room, got, from, 2000000000ll ) && got == 0, "an empty datagram is a datagram too" );

	os::net_address wrong = os::address_loopback ( os::address_family::V6, pair.two_at.port );

	report.expect ( os::udp_send ( pair.one, wrong, "x", 1 ) == os::socket_error::BAD_ADDRESS, "an IPv6 address on an IPv4 socket is refused" );

	os::udp_close ( pair.one );
	report.expect ( !os::udp_is_open ( pair.one ) && os::udp_send ( pair.one, pair.two_at, "x", 1 ) == os::socket_error::CLOSED, "a closed socket sends nothing" );
	stock::release ( room );

}

void tests::udp_sends_and_receives_on_ipv6_loopback ( check& report ) {

	socket_pair pair;

	if ( !sockets_pair_open ( report, os::address_family::V6, pair ) )
		return;

	uint8_t* room = static_cast < uint8_t* > ( stock::allocate ( SOCKETS_ROOM, stock::memory_tag::TESTS ) );
	int32_t got = 0;
	os::net_address from;
	uint8_t sent [ 1200 ];

	for ( int32_t i = 0; i < 1200; i++ )
		sent [ i ] = static_cast < uint8_t > ( i * 13 + 5 );

	report.expect ( pair.one_at.family == os::address_family::V6 && os::address_is_loopback ( pair.one_at ), "the socket sits on ::1" );
	report.expect ( os::udp_send ( pair.one, pair.two_at, sent, 1200 ) == os::socket_error::NONE, "a datagram is sent over IPv6" );
	report.expect ( sockets_receive_within ( pair.two, room, got, from, 2000000000ll ) && got == 1200 && stock::bytes_equal ( room, sent, 1200 ), "and arrives whole" );
	report.expect ( os::address_same ( from, pair.one_at ), "from the sender's IPv6 address" );
	stock::release ( room );

}

void tests::udp_carries_many_packets ( check& report ) {

	socket_pair pair;

	if ( !sockets_pair_open ( report, os::address_family::V4, pair ) )
		return;

	uint8_t* room = static_cast < uint8_t* > ( stock::allocate ( SOCKETS_ROOM, stock::memory_tag::TESTS ) );
	stock::list < uint8_t > seen;
	int32_t intact = 0;
	int32_t total = 2000;

	seen.fill ( total, 0 );

	for ( int32_t burst = 0; burst < total; burst += 50 ) {

		for ( int32_t i = burst; i < burst + 50; i++ ) {

			uint8_t packet [ 1000 ];

			for ( int32_t b = 0; b < 1000; b++ )
				packet [ b ] = static_cast < uint8_t > ( i + b );

			packet [ 0 ] = static_cast < uint8_t > ( i );
			packet [ 1 ] = static_cast < uint8_t > ( i >> 8 );
			os::udp_send ( pair.one, pair.two_at, packet, 1000 );

		}

		int32_t got = 0;
		os::net_address from;
		int32_t taken = 0;

		while ( taken < 50 && sockets_receive_within ( pair.two, room, got, from, 1000000000ll ) ) {

			taken++;

			int32_t index = room [ 0 ] | ( room [ 1 ] << 8 );
			bool fine = got == 1000 && index < total;

			for ( int32_t b = 2; b < 1000 && fine; b++ )
				fine = room [ b ] == static_cast < uint8_t > ( index + b );

			if ( fine && seen [ index ] == 0 ) {

				seen [ index ] = 1;
				intact++;

			}

		}

	}

	report.same ( intact, total, "every one of two thousand datagrams arrives once and intact" );
	stock::release ( room );

}

void tests::udp_carries_the_largest_datagram ( check& report ) {

	socket_pair pair;

	if ( !sockets_pair_open ( report, os::address_family::V4, pair ) )
		return;

	uint8_t* big = static_cast < uint8_t* > ( stock::allocate ( SOCKETS_ROOM, stock::memory_tag::TESTS ) );
	uint8_t* room = static_cast < uint8_t* > ( stock::allocate ( SOCKETS_ROOM, stock::memory_tag::TESTS ) );
	int32_t got = 0;
	os::net_address from;

	for ( int32_t i = 0; i < SOCKETS_ROOM; i++ )
		big [ i ] = static_cast < uint8_t > ( ( i * 7 ) ^ ( i >> 9 ) );

	report.expect ( os::udp_send ( pair.one, pair.two_at, big, SOCKETS_DATAGRAM_MOST ) == os::socket_error::NONE, "a datagram of 65507 bytes is sent" );
	report.expect ( sockets_receive_within ( pair.two, room, got, from, 2000000000ll ) && got == SOCKETS_DATAGRAM_MOST && stock::bytes_equal ( room, big, SOCKETS_DATAGRAM_MOST ), "and arrives whole" );
	report.expect ( os::udp_send ( pair.one, pair.two_at, big, SOCKETS_DATAGRAM_MOST + 1 ) == os::socket_error::TOO_BIG, "one byte more is refused before it is sent" );
	report.expect ( os::udp_send ( pair.one, pair.two_at, big, 3000 ) == os::socket_error::NONE, "a datagram larger than the reader's room is sent" );

	int64_t deadline = os::clock_now ( ) + 2000000000ll;
	os::socket_error read = os::socket_error::EMPTY;

	while ( read == os::socket_error::EMPTY && os::clock_now ( ) < deadline )
		read = os::udp_receive ( pair.two, room, 100, got, from );

	report.expect ( read == os::socket_error::TOO_BIG && got == 0, "and the small reader is told it did not fit" );
	report.expect ( os::udp_send ( pair.one, pair.two_at, "after", 5 ) == os::socket_error::NONE && sockets_receive_within ( pair.two, room, got, from, 2000000000ll ) && got == 5, "the socket still works afterwards" );
	stock::release ( big );
	stock::release ( room );

}

void tests::udp_survives_sending_to_a_closed_port ( check& report ) {

	socket_pair pair;

	if ( !sockets_pair_open ( report, os::address_family::V4, pair ) )
		return;

	os::net_address gone = pair.two_at;
	uint8_t* room = static_cast < uint8_t* > ( stock::allocate ( SOCKETS_ROOM, stock::memory_tag::TESTS ) );
	int32_t got = 0;
	os::net_address from;
	os::udp_socket third;

	os::udp_close ( pair.two );
	report.expect ( os::udp_open ( third, os::address_loopback ( os::address_family::V4, 0 ) ) == os::socket_error::NONE, "a third socket opens" );

	os::net_address third_at;

	os::udp_local ( third, third_at );

	for ( int32_t i = 0; i < 5; i++ )
		report.expect ( os::udp_send ( pair.one, gone, "anyone", 6 ) == os::socket_error::NONE, "sending to a closed port is not an error" );

	os::clock_rest ( 20000000ll );
	report.expect ( os::udp_receive ( pair.one, room, SOCKETS_ROOM, got, from ) == os::socket_error::EMPTY, "the refusal does not show up as a read error" );
	report.expect ( os::udp_send ( third, pair.one_at, "still here", 10 ) == os::socket_error::NONE && sockets_receive_within ( pair.one, room, got, from, 2000000000ll ) && got == 10 && os::address_same ( from, third_at ), "and the sender still hears others" );
	os::udp_close ( third );
	stock::release ( room );

}

void tests::udp_wait_keeps_its_time_limit ( check& report ) {

	socket_pair pair;

	if ( !sockets_pair_open ( report, os::address_family::V4, pair ) )
		return;

	os::udp_socket* list [ 2 ] = { &pair.one, &pair.two };
	bool ready [ 2 ] = { true, true };
	int64_t start = os::clock_now ( );
	int32_t found = os::udp_wait ( list, 2, 30000000ll, ready );
	int64_t took = os::clock_now ( ) - start;

	report.same ( found, 0, "nothing is ready on idle sockets" );
	report.expect ( !ready [ 0 ] && !ready [ 1 ], "and neither socket is marked" );
	report.expect ( took >= 20000000ll && took < 1500000000ll, stock::text ( stock::writer ( ).add ( "the wait lasts about its 30 ms limit, took " ).fixed ( static_cast < double > ( took ) / 1.0e6, 1 ).add ( " ms" ).get ( ) ).get ( ) );

	start = os::clock_now ( );
	found = os::udp_wait ( list, 2, 0, ready );
	took = os::clock_now ( ) - start;
	report.expect ( found == 0 && took < 500000000ll, "a zero limit only looks" );

}

void tests::udp_wait_finds_the_ready_socket ( check& report ) {

	socket_pair pair;

	if ( !sockets_pair_open ( report, os::address_family::V4, pair ) )
		return;

	os::udp_socket idle;

	os::udp_open ( idle, os::address_loopback ( os::address_family::V4, 0 ) );

	os::udp_socket* list [ 3 ] = { &idle, &pair.one, &pair.two };
	bool ready [ 3 ] = { false, false, false };

	os::udp_send ( pair.one, pair.two_at, "wake", 4 );

	int64_t start = os::clock_now ( );
	int32_t found = os::udp_wait ( list, 3, 5000000000ll, ready );
	int64_t took = os::clock_now ( ) - start;

	report.same ( found, 1, "one socket has a datagram waiting" );
	report.expect ( !ready [ 0 ] && !ready [ 1 ] && ready [ 2 ], "and it is the one it was sent to" );
	report.expect ( took < 2000000000ll, "the wait ends when the datagram is there, not at the limit" );

	os::udp_socket closed;

	list [ 0 ] = &closed;
	report.expect ( os::udp_wait ( list, 3, 0, ready ) == 1 && !ready [ 0 ] && ready [ 2 ], "a closed socket in the list is skipped" );
	os::udp_close ( idle );

}

void tests::sockets_tests ( suite& into ) {

	into.add ( "addresses_read_and_write_v4", addresses_read_and_write_v4 );
	into.add ( "addresses_read_and_write_v6_in_short_form", addresses_read_and_write_v6_in_short_form );
	into.add ( "addresses_refuse_malformed_text", addresses_refuse_malformed_text );
	into.add ( "udp_sends_and_receives_on_loopback", udp_sends_and_receives_on_loopback );
	into.add ( "udp_sends_and_receives_on_ipv6_loopback", udp_sends_and_receives_on_ipv6_loopback );
	into.add ( "udp_carries_many_packets", udp_carries_many_packets );
	into.add ( "udp_carries_the_largest_datagram", udp_carries_the_largest_datagram );
	into.add ( "udp_survives_sending_to_a_closed_port", udp_survives_sending_to_a_closed_port );
	into.add ( "udp_wait_keeps_its_time_limit", udp_wait_keeps_its_time_limit );
	into.add ( "udp_wait_finds_the_ready_socket", udp_wait_finds_the_ready_socket );

}