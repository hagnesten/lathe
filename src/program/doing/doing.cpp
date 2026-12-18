#include "program/doing/doing.h"
#include "program/commands/commands.h"
#include "workshop/actions/actions.h"
#include "code/live/session/session.h"
#include "world/lines/lines.h"
#include "os/files/files/files.h"
#include "os/process/console/console.h"
#include "os/time/clock/clock.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

int32_t program::doing_run ( const stock::list < stock::text >& arguments ) {

	stock::writer out;
	const char* file = arguments.count ( ) > 2 ? arguments [ 2 ].get ( ) : nullptr;
	const char* module = option_value ( arguments, "--module" );
	stock::writer line;

	for ( int32_t i = 3; i < arguments.count ( ); i++ ) {

		if ( arguments [ i ] == "--module" ) {

			i++;

			continue;

		}

		if ( line.size ( ) > 0 )
			line.letter ( ' ' );

		int32_t equals = arguments [ i ].find ( "=" );
		bool spaced = arguments [ i ].find ( " " ) >= 0 || arguments [ i ].find ( "\"" ) >= 0;

		if ( equals > 0 && spaced ) {

			line.add ( arguments [ i ].get ( ), equals + 1 ).letter ( '"' );

			for ( int32_t at = equals + 1; at < arguments [ i ].size ( ); at++ ) {

				if ( arguments [ i ] [ at ] == '"' || arguments [ i ] [ at ] == '\\' )
					line.letter ( '\\' );

				line.letter ( arguments [ i ] [ at ] );

			}

			line.letter ( '"' );

		} else {

			line.add ( arguments [ i ] );

		}

	}

	if ( !file || line.size ( ) == 0 ) {

		out.add ( "usage: lathe do <scene file> <action> [name=value ...] [--module <folder>]\n       lathe tools\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 2;

	}

	world::world* game = stock::create < world::world > ( stock::memory_tag::WORLD );
	world::schedule plan;
	code::live_session* live = stock::create < code::live_session > ( stock::memory_tag::CODE );
	world::scene_set set;
	workshop::document doc;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::list < uint8_t > bytes;
	stock::text why;
	int32_t result = 1;

	world::world_start ( *game );
	world::scenes_start ( set, static_cast < uint64_t > ( os::clock_now ( ) ) );

	if ( module ) {

		code::toolset tools;
		code::build_request asked;
		code::build_result made;
		stock::text sdk;

		code::live_start ( *live, *game, plan );
		code::tools_find ( code::tool_places_here ( nullptr ), tools );
		code::build_sdk_folder ( sdk );
		code::build_gather_folder ( stock::text ( module ), asked );
		asked.name = stock::text ( "module" );
		asked.sdk = sdk;
		asked.folder = stock::text ( stock::writer ( ).add ( module ).add ( "/../build/do" ).get ( ) );

		if ( code::live_add ( *live, tools, asked, made ) == LIVE_NONE ) {

			out.add ( "the module did not build or load: " ).add ( live->problem ).letter ( '\n' );
			code::problems_write ( made.report, out );
			module = nullptr;
			file = nullptr;

		}

	}

	uint32_t scene = 0;

	if ( file ) {

		bool exists = os::file_load ( stock::text ( file ), bytes ) == os::file_error::NONE;

		scene = exists ? world::scenes_load ( *game, set, file, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), why ) : world::scenes_open ( set, file );

		if ( scene == SCENE_NONE )
			out.add ( "cannot read the scene " ).add ( file ).add ( ": " ).add ( why ).letter ( '\n' );

	}

	if ( scene != SCENE_NONE && file ) {

		workshop::journal_open ( doc, file, *game, set, scene );
		workshop::actions_builtin ( registry );
		at.doc = &doc;
		at.actor = stock::text ( "command line" );

		workshop::action_result done = workshop::actions_command ( registry, at, line.get ( ) );

		if ( done.fine && workshop::journal_dirty ( doc ) ) {

			stock::lines_writer saved;

			world::scenes_save ( *game, scene, saved );

			if ( os::file_replace ( stock::text ( file ), saved.out.get ( ), saved.out.size ( ) ) != os::file_error::NONE ) {

				done.fine = false;
				done.message = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( file ).get ( ) );

			}

		}

		out.add ( done.fine ? "" : "refused: " ).add ( done.message );

		if ( !done.value.empty ( ) )
			out.add ( " " ).add ( done.value );

		out.letter ( '\n' );
		result = done.fine ? 0 : 1;

	}

	os::console_write ( out.get ( ), out.size ( ) );
	code::live_stop ( *live );
	stock::destroy ( live );
	stock::destroy ( game );

	return result;

}

int32_t program::doing_tools ( ) {

	workshop::action_registry registry;
	stock::json_writer out;

	workshop::actions_builtin ( registry );
	out.pretty = true;
	workshop::actions_tools ( registry, out );
	out.out.letter ( '\n' );
	os::console_write ( out.out.get ( ), out.out.size ( ) );

	return 0;

}