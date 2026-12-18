#include "program/serving/serving.h"
#include "program/commands/commands.h"
#include "program/doing/doing.h"
#include "workshop/mcp/mcp.h"
#include "os/process/console/console.h"
#include "os/files/files/files.h"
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
	stock::list < code::module_entry > modules;

	for ( code::live_module* one : state.live->modules )
		modules.push ( one->loaded->entry );

	state.at.play = play;
	state.at.modules = &modules;
	state.at.opener = doing_opener;
	state.at.opener_given = &state;
	state.at.registry = &state.registry;

	if ( state.at.game && !state.opened.actions.empty ( ) ) {

		stock::list < uint8_t > bytes;
		stock::text why;
		stock::text path = workshop::project_path ( state.opened, state.opened.actions );

		if ( os::file_load ( path, bytes ) != os::file_error::NONE || !play::play_controls ( *play, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), why ) ) {

			stock::writer note;

			note.add ( "lathe: the action file " ).add ( path ).add ( " was not read" ).add ( why.empty ( ) ? "" : ": " ).add ( why ).letter ( '\n' );
			os::console_error ( note.get ( ), note.size ( ) );

		}

	}

	workshop::mcp_server server;
	stock::list < char > pending;
	char* chunk = static_cast < char* > ( stock::allocate ( SERVING_CHUNK, stock::memory_tag::EDITOR ) );

	workshop::mcp_start ( server, state.registry, state.at );

	while ( true ) {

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

					if ( !doing_save ( state, why ) )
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
	stock::destroy ( play );
	state.at.play = nullptr;
	doing_close ( state );

	return 0;

}