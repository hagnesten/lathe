#include "program/dedicated/dedicated.h"
#include "program/commands/commands.h"
#include "program/doing/doing.h"
#include "net/sessions/server_side/server_side.h"
#include "net/sessions/rules/rules.h"
#include "play/session/session.h"
#include "code/live/session/session.h"
#include "os/process/console/console.h"
#include "os/time/clock/clock.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

bool program::dedicated_address ( const stock::list < stock::text >& arguments, os::net_address& out, stock::text& why ) {

	const char* given = option_value ( arguments, "--port" );
	uint32_t port = DEDICATED_PORT;

	if ( given ) {

		stock::scanned read = stock::scan_natural ( given, stock::length ( given ), port );

		if ( !read.fine || read.used != stock::length ( given ) || port > 65535 ) {

			why = stock::text ( stock::writer ( ).add ( "--port takes a number from 0 to 65535, not " ).add ( given ).get ( ) );

			return false;

		}

	}

	out = option_given ( arguments, "--public" ) ? os::address_every ( os::address_family::V4, static_cast < uint16_t > ( port ) ) : os::address_loopback ( os::address_family::V4, static_cast < uint16_t > ( port ) );

	return true;

}

int32_t program::dedicated_run ( const stock::list < stock::text >& arguments ) {

	stock::text why;
	os::net_address at;
	stock::writer said;

	if ( !option_value ( arguments, "--project" ) ) {

		said.add ( "lathe serve needs a project: lathe serve --project <file> [--port n] [--public] [--clients n] [--ticks n]\n" );
		os::console_error ( said.get ( ), said.size ( ) );

		return 1;

	}

	if ( !dedicated_address ( arguments, at, why ) ) {

		said.add ( "lathe: " ).add ( why ).letter ( '\n' );
		os::console_error ( said.get ( ), said.size ( ) );

		return 1;

	}

	doing_state state;
	stock::writer opened;

	if ( !doing_project ( state, arguments, option_value ( arguments, "--scene" ), "server", opened ) ) {

		os::console_error ( opened.get ( ), opened.size ( ) );
		doing_close ( state );

		return 1;

	}

	play::play_state* play = stock::create < play::play_state > ( stock::memory_tag::NET );
	net::server_side* server = stock::create < net::server_side > ( stock::memory_tag::NET );
	stock::list < code::module_entry > modules;
	int32_t code = 0;

	code::live_entries ( *state.live, LIVE_NONE, nullptr, modules );
	state.at.play = play;
	state.at.modules = &modules;
	doing_controls ( state, *play );

	workshop::action_result started = workshop::actions_command ( state.registry, state.at, "play_start paused=true" );

	net::server_settings settings;

	net::rules_serve ( state.opened.online, settings );
	settings.link.links_most = stock::clamp ( option_number ( arguments, "--clients", settings.link.links_most ), 1, 1024 );
	settings.moments = play->time.moments;
	settings.moments.whole = input::actions_whole ( play->controls );

	if ( !started.fine || !play->in ) {

		said.add ( "lathe: the game did not start: " ).add ( started.message ).letter ( '\n' );
		code = 1;

	} else if ( !net::server_side_open ( *server, *play->in, play->plan, settings, &at, nullptr, why ) ) {

		said.add ( "lathe: the server did not open on " ).add ( os::address_print ( at ) ).add ( ": " ).add ( why ).letter ( '\n' );
		code = 1;

	}

	if ( code != 0 ) {

		os::console_error ( said.get ( ), said.size ( ) );
		stock::destroy ( server );
		state.at.play = nullptr;
		stock::destroy ( play );
		doing_close ( state );

		return code;

	}

	play->host.output.rewinder = server;
	play->host.output.ray_seen = net::server_side_ray_given;

	int64_t step = static_cast < int64_t > ( server->step * 1.0e9 );
	int32_t most = option_number ( arguments, "--ticks", 0 );
	int64_t next = os::clock_now ( );
	int64_t reported = next;
	int32_t done = 0;

	said.add ( "lathe: serving " ).add ( state.opened.name.empty ( ) ? "the game" : state.opened.name.get ( ) ).add ( " on " ).add ( os::address_print ( net::endpoint_address ( server->link ) ) ).add ( " at " ).fixed ( 1.0 / server->step, 2 ).add ( " ticks a second for up to " ).number ( settings.link.links_most ).add ( " players\n" );
	os::console_write ( said.get ( ), said.size ( ) );

	while ( most <= 0 || done < most ) {

		os::clock_rest_until ( next );

		if ( !net::server_side_tick ( *server, os::clock_now ( ) ) ) {

			stock::writer failed;

			failed.add ( "lathe: the tick failed: " ).add ( server->problem ).letter ( '\n' );
			os::console_error ( failed.get ( ), failed.size ( ) );
			code = 1;

			break;

		}

		done++;
		next += step;

		int64_t now = os::clock_now ( );

		if ( now - next > DEDICATED_BEHIND_MOST )
			next = now;

		if ( now - reported >= DEDICATED_REPORT_EVERY ) {

			stock::writer line;

			line.add ( "lathe: tick " ).number ( server->tick ).add ( ", " ).number ( net::server_side_clients ( *server ) ).add ( " players, last snapshot " ).number ( server->last_snapshot ).add ( " bytes\n" );
			os::console_write ( line.get ( ), line.size ( ) );
			reported = now;

		}

	}

	stock::writer ended;

	ended.add ( "lathe: stopped after " ).number ( done ).add ( " ticks\n" );
	os::console_write ( ended.get ( ), ended.size ( ) );
	net::server_side_close ( *server, os::clock_now ( ) );
	play->host.output.rewinder = nullptr;
	play->host.output.ray_seen = nullptr;
	workshop::actions_command ( state.registry, state.at, "play_stop" );
	stock::destroy ( server );
	state.at.play = nullptr;
	stock::destroy ( play );
	doing_close ( state );

	return code;

}