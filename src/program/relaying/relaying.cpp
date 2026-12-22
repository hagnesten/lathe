#include "program/relaying/relaying.h"
#include "program/commands/commands.h"
#include "program/dedicated/dedicated.h"
#include "os/process/console/console.h"
#include "os/process/stopping/stopping.h"
#include "os/time/clock/clock.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

bool program::relaying_option ( const stock::list < stock::text >& arguments, const char* name, int32_t most, int32_t& out, stock::text& why ) {

	const char* given = option_value ( arguments, name );
	uint32_t number = 0;

	if ( !given )
		return true;

	stock::scanned read = stock::scan_natural ( given, stock::length ( given ), number );

	if ( !read.fine || read.used != stock::length ( given ) || number == 0 || number > static_cast < uint32_t > ( most ) ) {

		why = stock::writer ( ).add ( name ).add ( " takes a number from 1 to " ).number ( most ).add ( ", not " ).add ( given ).take ( );

		return false;

	}

	out = static_cast < int32_t > ( number );

	return true;

}

int32_t program::relaying_run ( const stock::list < stock::text >& arguments ) {

	net::relay_settings settings;
	int32_t port = HOSTED_RELAY_PORT;
	int32_t rate = settings.room_rate / 1000;
	stock::text why;

	if ( !relaying_option ( arguments, "--port", 65535, port, why ) || !relaying_option ( arguments, "--games", RELAYING_ROOMS_MOST, settings.rooms_most, why ) || !relaying_option ( arguments, "--guests", RELAYING_GUESTS_MOST, settings.guests_most, why ) || !relaying_option ( arguments, "--rate", RELAYING_RATE_MOST, rate, why ) ) {

		dedicated_fail ( "the relay did not start", why );

		return 1;

	}

	settings.room_rate = rate * 1000;

	net::relay* made = stock::create < net::relay > ( stock::memory_tag::NET );
	net::net_wire on;
	os::net_address at = os::address_moved ( option_given ( arguments, "--public" ) ? os::address_every ( os::address_family::V4, 0 ) : os::address_loopback ( os::address_family::V4, 0 ), static_cast < uint16_t > ( port ) );
	os::socket_error failed = os::socket_error::NONE;
	bool fine = net::rooms_start ( *made, settings, why );

	if ( fine && !net::wire_open_socket ( on, at, failed ) ) {

		why = stock::text ( os::socket_error_name ( failed ) );
		fine = false;

	}

	if ( fine )
		relaying_loop ( *made, on, option_number ( arguments, "--seconds", 0 ) );
	else
		dedicated_fail ( stock::writer ( ).add ( "the relay did not open on " ).add ( os::address_print ( at ) ).get ( ), why );

	net::wire_close ( on );
	stock::destroy ( made );

	return fine ? 0 : 1;

}

void program::relaying_pass ( net::relay& of, net::net_wire& on, int64_t now ) {

	stock::list < uint8_t > room;
	stock::list < net::relay_sent > out;
	os::net_address from;
	int32_t got = 0;

	room.resize ( SOCKETS_ROOM );

	for ( int32_t taken = 0; taken < ENDPOINT_RECEIVES_MOST && net::wire_receive ( on, room.data ( ), room.count ( ), got, from ); taken++ )
		net::rooms_take ( of, room.data ( ), got, from, now, out );

	net::rooms_update ( of, now, out );

	for ( const net::relay_sent& one : out )
		net::wire_send ( on, one.to, one.bytes.data ( ), one.bytes.count ( ) );

}

void program::relaying_loop ( net::relay& of, net::net_wire& on, int32_t seconds ) {

	int64_t began = os::clock_now ( );
	int64_t reported = began;
	stock::writer said;

	said.add ( "lathe: relaying on " ).add ( os::address_print ( on.address ) ).add ( " for up to " ).number ( of.settings.rooms_most ).add ( " games\n" );
	os::console_write ( said.get ( ), said.size ( ) );
	os::stopping_begin ( );

	while ( !os::stopping_asked ( ) && ( seconds <= 0 || os::clock_now ( ) - began < seconds * 1000000000ll ) ) {

		os::udp_socket* waited = &on.socket;
		bool ready = false;

		os::udp_wait ( &waited, 1, RELAYING_WAIT, &ready );

		int64_t now = os::clock_now ( );

		relaying_pass ( of, on, now );

		if ( now - reported < RELAYING_REPORT_EVERY )
			continue;

		stock::writer line;

		line.add ( "lathe: " ).number ( net::rooms_count ( of ) ).add ( " games, " ).number ( net::rooms_guests ( of ) ).add ( " guests, " ).number ( of.counters.carried_bytes / 1000 ).add ( " KB carried, " ).number ( of.counters.over ).add ( " packets over a game's rate, " ).number ( of.counters.refused ).add ( " refused\n" );
		os::console_write ( line.get ( ), line.size ( ) );
		reported = now;

	}

}