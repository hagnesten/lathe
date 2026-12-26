#include "program/serving/serving.h"
#include "program/commands/commands.h"
#include "program/doing/doing.h"
#include "workshop/mcp/mcp.h"
#include "workshop/calling/calling.h"
#include "workshop/networking/networking.h"
#include "workshop/sharing/orders/orders.h"
#include "workshop/testing/testing.h"
#include "os/process/console/console.h"
#include "os/files/files/files.h"
#include "os/time/clock/clock.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

int32_t program::serving_run ( const stock::list < stock::text >& arguments ) {

	doing_state state;
	stock::writer opened;

	if ( !doing_project ( state, arguments, option_value ( arguments, "--scene" ), "", opened ) ) {

		os::console_error ( opened.get ( ), opened.size ( ) );
		doing_close ( state );

		return 1;

	}

	play::play_state* play = stock::create < play::play_state > ( stock::memory_tag::EDITOR );
	workshop::network_play network;
	workshop::testing_state tests;
	stock::list < code::module_entry > modules;

	for ( code::live_module* one : state.live->modules )
		modules.push ( one->loaded->entry );

	state.at.play = play;
	state.at.network = &network;
	state.at.modules = &modules;
	state.at.testing = &tests;
	state.at.opener = doing_opener;
	state.at.opener_given = &state;
	state.at.registry = &state.registry;

	doing_controls ( state, *play );

	workshop::share_session sharing;
	const char* invite = option_value ( arguments, "--join" );
	bool here = invite && stock::equal ( invite, "here" );

	state.at.sharing = &sharing;

	if ( invite && !serving_join ( state, invite ) && !here ) {

		stock::destroy ( play );
		doing_close ( state );

		return 1;

	}

	workshop::mcp_server server;
	stock::list < char > pending;
	char* chunk = static_cast < char* > ( stock::allocate ( SERVING_CHUNK, stock::memory_tag::EDITOR ) );

	workshop::mcp_start ( server, state.registry, state.at );

	int64_t joined_by = os::clock_now ( ) + SERVING_JOIN_WAIT;

	while ( sharing.state != workshop::share_state::OFF && sharing.state != workshop::share_state::OPEN && os::clock_now ( ) < joined_by ) {

		serving_share ( sharing );
		os::clock_rest ( SERVING_JOIN_STEP );

	}

	while ( true ) {

		if ( sharing.state != workshop::share_state::OFF ) {

			serving_share ( sharing );

			if ( !os::console_wait ( SERVING_SHARE_WAIT ) )
				continue;

		}

		int64_t got = os::console_read ( chunk, SERVING_CHUNK );

		if ( got <= 0 )
			break;

		pending.add ( chunk, static_cast < int32_t > ( got ) );

		int32_t start = 0;

		for ( int32_t at = 0; at < pending.count ( ); at++ ) {

			if ( pending [ at ] != '\n' )
				continue;

			int32_t end = at;

			if ( end > start && pending [ end - 1 ] == '\r' )
				end--;

			if ( end > start ) {

				stock::writer answer;
				int64_t before = server.calls;

				if ( workshop::mcp_handle ( server, pending.data ( ) + start, end - start, answer ) ) {

					answer.letter ( '\n' );
					os::console_write ( answer.get ( ), answer.size ( ) );

				}

				if ( server.calls != before && !server.feed.empty ( ) ) {

					const workshop::activity_line& line = server.feed.back ( );
					stock::writer note;
					stock::text why;

					note.add ( "lathe: " ).add ( line.actor ).add ( " ran " ).add ( line.tool );

					if ( !line.summary.empty ( ) )
						note.letter ( ' ' ).add ( line.summary );

					note.add ( line.fine ? ": " : ": refused, " ).add ( line.result ).letter ( '\n' );

					serving_tell ( sharing, line );

					bool saves = ( !invite || here ) && ( sharing.state == workshop::share_state::OFF || sharing.hosting );

					if ( saves && !doing_save ( state, why ) )
						note.add ( "lathe: " ).add ( why ).letter ( '\n' );

					os::console_error ( note.get ( ), note.size ( ) );

				}

			}

			start = at + 1;

		}

		if ( start > 0 ) {

			stock::list < char > rest;

			rest.add ( pending.data ( ) + start, pending.count ( ) - start );
			pending = stock::move ( rest );

		}

		if ( pending.count ( ) > SERVING_LINE_MOST )
			pending.clear ( );

	}

	stock::release ( chunk );
	workshop::sharing_finish ( sharing );
	workshop::networking_end ( network );
	stock::destroy ( play );
	state.at.play = nullptr;
	state.at.testing = nullptr;
	state.at.network = nullptr;
	state.at.sharing = nullptr;
	doing_close ( state );

	return 0;

}

bool program::serving_join ( doing_state& state, const char* invite ) {

	workshop::action_result done = workshop::actions_command ( state.registry, state.at, workshop::action_line ( "share_join" ).text ( "name", "Agent" ).text ( "invitation", invite ).take ( ).get ( ) );
	stock::text said = stock::writer ( ).add ( "lathe: " ).add ( done.message ).letter ( '\n' ).take ( );

	os::console_error ( said.get ( ), said.size ( ) );

	return done.fine;

}

void program::serving_share ( workshop::share_session& sharing ) {

	workshop::share_state before = sharing.state;

	workshop::sharing_place_changed ( sharing );
	workshop::sharing_update ( sharing, os::clock_now ( ) );

	if ( sharing.state == before )
		return;

	stock::text said = stock::writer ( ).add ( "lathe: " ).add ( sharing.problem.empty ( ) ? workshop::orders_state ( sharing ) : sharing.problem.get ( ) ).letter ( '\n' ).take ( );

	os::console_error ( said.get ( ), said.size ( ) );

}

void program::serving_tell ( workshop::share_session& sharing, const workshop::activity_line& line ) {

	workshop::share_activity made;

	made.actor = line.actor;
	made.tool = line.tool;
	made.summary = line.summary;
	made.result = line.result;
	made.fine = line.fine;
	workshop::sharing_tell ( sharing, made );

}