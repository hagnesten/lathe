#include "program/dedicated/dedicated.h"
#include "workshop/playing/playing.h"
#include "program/commands/commands.h"
#include "program/doing/doing.h"
#include "program/running/running.h"
#include "play/recording/recording.h"
#include "net/transport/handshake/handshake.h"
#include "os/files/files/files.h"
#include "os/process/crashing/crashing.h"
#include "os/process/console/console.h"
#include "os/process/stopping/stopping.h"
#include "os/random/entropy/entropy.h"
#include "os/time/clock/clock.h"
#include "world/binary/binary.h"
#include "workshop/hub/hub.h"
#include "match/levels/levels.h"
#include "match/repeating/repeating.h"
#include "code/build/driver/driver.h"
#include "stock/codecs/hex/hex.h"
#include "stock/strings/paths/paths.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

bool program::dedicated_address ( const stock::list < stock::text >& arguments, os::net_address& out, stock::text& why ) {

	const char* given = option_value ( arguments, "--port" );
	uint32_t port = LATHE_ONLINE_PORT;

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

	if ( !option_value ( arguments, "--project" ) ) {

		dedicated_fail ( "lathe serve needs a project", stock::text ( "lathe serve --project <file> [--port n] [--public] [--clients n] [--password word] [--host-password word] [--identity file] [--level name] [--feed port] [--record file] [--repeat file] [--share] [--list name] [--details text] [--matches kind] [--relay address] [--ticks n]" ) );

		return 1;

	}

	doing_state state;
	stock::writer opened;
	stock::text scene ( option_value ( arguments, "--scene" ) );
	stock::text level ( option_value ( arguments, "--level" ) );
	stock::text root = workshop::hub_place ( code::build_absolute ( stock::text ( option_value ( arguments, "--project" ) ) ), stock::text ( ) );

	if ( !level.empty ( ) )
		scene = stock::path_join ( root, net::levels_scene ( level ) );

	if ( !doing_project ( state, arguments, scene.empty ( ) ? nullptr : scene.get ( ), "server", opened ) ) {

		os::console_error ( opened.get ( ), opened.size ( ) );
		doing_close ( state );

		return 1;

	}

	match::match_game game;
	play::play_state* controls = stock::create < play::play_state > ( stock::memory_tag::NET );

	doing_controls ( state, *controls );
	game.presses = input::actions_rules ( controls->controls );
	stock::destroy ( controls );
	workshop::playing_freshen ( state.doc, state.opened );
	world::binary_write ( *state.game, game.world );
	game.authored = state.game;
	code::live_entries ( *state.live, LIVE_NONE, nullptr, game.modules );
	game.time = state.opened.time;
	game.layers = state.opened.layers;
	game.rules = state.opened.online;

	game.root = root;

	stock::text why;
	int32_t code = 1;

	if ( level.empty ( ) || match::level_make ( root, level, game.level, why ) )
		code = dedicated_serve ( arguments, state.opened.name, game );
	else
		dedicated_fail ( "the level cannot be served", why );

	doing_close ( state );

	return code;

}

int32_t program::dedicated_serve ( const stock::list < stock::text >& arguments, const stock::text& name, match::match_game& game ) {

	const net::rule_setting& players = *net::rules_find ( "server_players" );
	os::net_address at;
	stock::text why;

	if ( const char* clients = option_value ( arguments, "--clients" ) ) {

		if ( !net::rules_set ( game.rules, stock::text ( players.field ), stock::text ( clients ), why ) ) {

			dedicated_fail ( "--clients was not taken", why );

			return 1;

		}

	}

	game.password = stock::text ( option_value ( arguments, "--password" ) );
	game.host_password = stock::text ( option_value ( arguments, "--host-password" ) );
	if ( const char* recorded = option_value ( arguments, "--repeat" ) )
		return dedicated_repeat ( game, stock::text ( recorded ) );

	if ( option_given ( arguments, "--say" ) && option_given ( arguments, "--record" ) ) {

		dedicated_fail ( "the server did not start", stock::text ( "a recording starts from the scene, so --say cannot go with --record" ) );

		return 1;

	}

	dedicated_relay ( arguments, game.rules );

	if ( !dedicated_address ( arguments, at, why ) ) {

		dedicated_fail ( "the server has no address", why );

		return 1;

	}

	const char* lasting = option_value ( arguments, "--identity" );

	if ( lasting && !dedicated_identity ( stock::text ( lasting ), game.identity, why ) ) {

		dedicated_fail ( "the server has no lasting key", why );

		return 1;

	}

	const char* told = option_value ( arguments, "--feed" );
	match::match_feed feed;

	if ( told && !match::feeding_open ( feed, game.rules.feed, told, why ) ) {

		dedicated_fail ( "the match feed did not start", why );

		return 1;

	}

	match::hosted* made = stock::create < match::hosted > ( stock::memory_tag::NET );
	int32_t code = 1;

	if ( match::hosted_open ( *made, game, net::sim_settings ( ), &at, nullptr, why ) ) {

		play::game_tape tape;
		play::log_file log;
		const char* logged = option_value ( arguments, "--log" );
		const char* listed = option_value ( arguments, "--list" );
		const char* matches = option_value ( arguments, "--matches" );
		bool shared = ( !listed && !matches && !option_given ( arguments, "--share" ) ) || match::hosted_share ( *made, game.rules, stock::text ( ), os::clock_now ( ), why );

		made->listed = stock::text ( listed );
		made->matches = stock::text ( matches );
		made->details = stock::text ( option_value ( arguments, "--details" ) );

		if ( !shared )
			dedicated_fail ( "the game was not shared", why );

		bool kept = !logged || play::logging_open ( log, stock::text ( logged ), why );

		if ( !kept )
			dedicated_fail ( "the server did not start", why );

		stock::writer answered;
		bool heard = running_say ( made->play, arguments, answered );

		os::console_write ( answered.get ( ), answered.size ( ) );

		if ( shared && kept && heard && dedicated_tape ( tape, *made, game, option_value ( arguments, "--record" ) ) ) {

			stock::writer said;

			said.add ( "lathe: serving " ).add ( name.empty ( ) ? "the game" : name.get ( ) ).add ( " on " ).add ( os::address_print ( net::endpoint_address ( made->server.link ) ) );

			if ( !game.level.name.empty ( ) )
				said.add ( ", level " ).add ( game.level.name ).letter ( ',' );

			said.add ( " at " ).fixed ( 1.0 / made->server.step, 2 ).add ( " ticks a second for up to " ).number ( made->server.settings.players ).add ( " players\n" );

			if ( lasting )
				said.add ( "lathe: its key is " ).add ( stock::hex_write ( made->server.link.open_key, PACKETS_KEY_BYTES ) ).add ( ", which players put behind a # after the address\n" );

			os::console_write ( said.get ( ), said.size ( ) );
			code = dedicated_loop ( *made, feed, tape, log, option_number ( arguments, "--ticks", 0 ) );

		}

		match::repeating_keep ( tape.kept, *made, 1 );

		if ( !play::taping_close ( tape, why ) )
			dedicated_fail ( "the end of the recording was not written", why );

		match::hosted_close ( *made, os::clock_now ( ) );

	} else {

		dedicated_fail ( stock::writer ( ).add ( "the server did not open on " ).add ( os::address_print ( at ) ).get ( ), why );

	}

	stock::destroy ( made );

	return code;

}

bool program::dedicated_identity ( const stock::text& path, uint8_t* out, stock::text& why ) {

	stock::list < uint8_t > kept;
	os::file_error error = os::file_load ( path, kept );

	if ( error == os::file_error::NONE ) {

		stock::text letters ( reinterpret_cast < const char* > ( kept.data ( ) ), kept.count ( ) );

		if ( net::handshake_key_read ( letters.get ( ), out ) )
			return true;

		why = stock::writer ( ).add ( path ).add ( " holds something other than a key" ).take ( );

		return false;

	}

	if ( error != os::file_error::NOT_FOUND || !os::entropy_fill ( out, PACKETS_KEY_BYTES ) ) {

		why = stock::writer ( ).add ( path ).add ( ": " ).add ( os::file_error_name ( error ) ).take ( );

		return false;

	}

	stock::text letters = stock::hex_write ( out, PACKETS_KEY_BYTES );

	error = os::file_save ( path, letters.get ( ), letters.size ( ) );

	if ( error != os::file_error::NONE )
		why = stock::writer ( ).add ( path ).add ( ": " ).add ( os::file_error_name ( error ) ).take ( );

	return error == os::file_error::NONE;

}

void program::dedicated_relay ( const stock::list < stock::text >& arguments, net::session_rules& rules ) {

	if ( const char* relay = option_value ( arguments, "--relay" ) )
		rules.relay = stock::text ( relay );

}

void program::dedicated_code ( const net::route& through, net::route_state& known ) {

	stock::writer line;
	stock::text code;

	if ( through.state == known )
		return;

	if ( through.state == net::route_state::OPEN ) {

		net::notes_code_say ( through.code, code );
		line.add ( "lathe: join with the code " ).add ( code ).letter ( '\n' );
		os::console_write ( line.get ( ), line.size ( ) );

	}

	if ( through.state == net::route_state::FAILED )
		dedicated_fail ( "the game is not shared", stock::text ( net::notes_refusal_name ( through.refusal ) ) );

	known = through.state;

}

int32_t program::dedicated_repeat ( const match::match_game& game, const stock::text& path ) {

	world::world_replay tape;
	stock::text why;
	stock::writer said;

	if ( !play::recording_load ( path, tape, why ) ) {

		dedicated_fail ( "the recording cannot be run again", why );
		return 1;

	}

	world::replay_check done = match::repeating_run ( tape, game );

	if ( !done.fine ) {

		dedicated_fail ( "the recording did not come out the same", done.problem );
		return 1;

	}

	said.add ( "lathe: " ).add ( path ).add ( " came out the same again, all " ).number ( done.ticks ).add ( " ticks\n" );
	os::console_write ( said.get ( ), said.size ( ) );

	return 0;

}

bool program::dedicated_tape ( play::game_tape& into, match::hosted& of, const match::match_game& game, const char* path ) {

	stock::text why;

	if ( path )
		match::repeating_begin ( into.kept, of, game );

	if ( !path || play::taping_open ( into, stock::text ( path ), of.play, RECORDING_SERVER, why ) )
		return true;

	dedicated_fail ( "the recording did not start", why );

	return false;

}

void program::dedicated_note ( play::game_tape& into, match::hosted& of ) {

	stock::text why;

	if ( into.out.is_open ( ) )
		match::repeating_keep ( into.kept, of, REPEATING_TICKS );

	if ( !into.out.is_open ( ) || of.server.tick % of.server.settings.snapshot_every != 0 || play::taping_tick ( into, of.play, of.server.tick, why ) )
		return;

	dedicated_fail ( "the recording ended", why );
	into.out.close ( );
	of.play.hearing.noting = false;
	of.server.causes.on = false;

}

int32_t program::dedicated_loop ( match::hosted& of, match::match_feed& feed, play::game_tape& tape, play::log_file& log, int32_t most ) {

	net::server_side& server = of.server;
	int64_t next = os::clock_now ( );
	int64_t reported = next;
	int64_t told = 0;
	int32_t done = 0;
	bool fine = true;
	net::route_state shared = net::route_state::OFF;

	os::stopping_begin ( );

	while ( fine && ( most <= 0 || done < most ) && !os::stopping_asked ( ) ) {

		os::clock_rest_until ( next );
		fine = match::hosted_timed_tick ( of, os::clock_now ( ) );
		match::feeding_update ( feed, *of.play.in, os::clock_now ( ) );
		dedicated_note ( tape, of );
		os::crashing_tick ( of.play.ticks );
		dedicated_tell ( of.play.telling, log, told );
		dedicated_code ( server.link.wire.through, shared );
		done++;
		next += static_cast < int64_t > ( net::server_side_interval ( server ) * 1.0e9 );

		for ( const net::odd_timing& one : server.odd ) {

			stock::writer line;

			line.add ( "lathe: odd timing, " );
			net::habits_say ( one, line );
			line.letter ( '\n' );
			os::console_write ( line.get ( ), line.size ( ) );

		}

		server.odd.clear ( );

		int64_t now = os::clock_now ( );

		if ( now - next > DEDICATED_BEHIND_MOST )
			next = now;

		if ( now - reported >= DEDICATED_REPORT_EVERY ) {

			stock::writer line;

			line.add ( "lathe: tick " ).number ( server.tick ).add ( ", " ).number ( net::server_side_clients ( server ) ).add ( " players, last snapshot " ).number ( server.last_snapshot ).add ( " bytes, " ).number ( static_cast < int64_t > ( server.replicas.load * 100.0f ) ).add ( "% of its time in use\n" );
			os::console_write ( line.get ( ), line.size ( ) );
			reported = now;

		}

	}

	if ( !fine )
		dedicated_fail ( "the tick failed", of.play.problem );

	stock::writer ended;

	ended.add ( "lathe: stopped after " ).number ( done ).add ( " ticks\n" );
	os::console_write ( ended.get ( ), ended.size ( ) );

	return fine ? 0 : 1;

}

void program::dedicated_tell ( play::telling_state& from, play::log_file& log, int64_t& told ) {

	stock::writer said;

	play::logging_since ( from, told, lathe::report_level::NOTE, false, said );

	for ( const play::telling_line& one : from.lines )
		if ( one.serial > told )
			os::crashing_say ( one.words );

	told = from.serial;
	os::console_write ( said.get ( ), said.size ( ) );
	play::logging_put ( log, from );

}

void program::dedicated_fail ( const char* what, const stock::text& why ) {

	stock::writer said;

	said.add ( "lathe: " ).add ( what ).add ( ": " ).add ( why ).letter ( '\n' );
	os::console_error ( said.get ( ), said.size ( ) );

}