#include "program/doing/doing.h"
#include "world/tags/tags.h"
#include "animation/skeletal/shelf/shelf.h"
#include "workshop/browsing/browsing.h"
#include "program/commands/commands.h"
#include "workshop/adopting/adopting.h"
#include "workshop/browsing/browsing.h"
#include "workshop/imports/imports.h"
#include "workshop/retaining/retaining.h"
#include "world/lines/lines.h"
#include "play/drawing/drawing.h"
#include "play/bodies/bodies.h"
#include "play/hitting/hitting.h"
#include "play/following/following.h"
#include "play/moving/moving.h"
#include "play/probing/probing.h"
#include "play/flattening/flatten/flatten.h"
#include "play/flattening/handover/handover.h"
#include "play/navigating/navigating.h"
#include "code/build/projects/projects.h"
#include "os/files/files/files.h"
#include "os/process/console/console.h"
#include "os/time/clock/clock.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/scenes/scenes.h"

bool program::doing_open ( doing_state& state, const char* file, const char* module, const char* actor, stock::writer& out, const char* build_name ) {

	stock::list < uint8_t > bytes;
	stock::text why;

	state.game = stock::create < world::world > ( stock::memory_tag::WORLD );
	state.live = stock::create < code::live_session > ( stock::memory_tag::CODE );
	world::world_start ( *state.game );
	world::scenes_start ( state.set, static_cast < uint64_t > ( os::clock_now ( ) ) );

	if ( state.registry.actions.empty ( ) )
		workshop::actions_builtin ( state.registry );

	state.at.actor = stock::text ( actor ? actor : "" );
	state.at.registry = &state.registry;

	code::live_start ( *state.live, *state.game, state.plan );
	state.live->host.output.lineup = &state.lineup;
	state.live->host.output.films = &state.films;
	state.live->host.output.kept = &state.kept;
	play::drawing_add ( state.plan, &state.live->host.output );
	play::handover_add ( state.plan, &state.game->types );
	play::bodies_add ( state.plan, &state.game->types );
	play::moving_add ( state.plan, &state.game->types );
	play::following_add ( state.plan );
	play::flatten_add ( state.plan, &state.game->types );
	play::navigating_add ( state.plan, &state.game->types );
	state.live->host.output.parts = play::hitting_parts;
	state.live->host.output.probe = play::probing_run;
	state.live->host.output.probe_many = play::probing_many;

	if ( module ) {

		code::toolset tools;
		code::build_request asked;
		code::build_result made;
		stock::text sdk;

		code::tools_find ( code::tool_places_here ( nullptr ), tools );
		code::build_sdk_folder ( sdk );
		state.module_folder = code::build_absolute ( stock::text ( module ) );
		code::build_gather_folder ( stock::text ( module ), asked );
		asked.name = stock::text ( "module" );
		asked.sdk = sdk;
		asked.folder = stock::path_join ( stock::path_parent ( stock::path_parent ( sdk ) ), stock::text ( stock::writer ( ).add ( "build/modules/" ).add ( build_name ? stock::text ( build_name ) : stock::path_name ( stock::text ( module ) ) ).get ( ) ) );
		asked.launch = state.launch;
		asked.compiler = state.opened.compiler;

		if ( asked.launch.empty ( ) ) {

			stock::writer launch;

			launch.add ( "--editor --module \"" ).add ( code::projects_backslashes ( state.module_folder ) ).letter ( '"' );

			if ( file )
				launch.add ( " --scene \"" ).add ( code::projects_backslashes ( code::build_absolute ( stock::text ( file ) ) ) ).letter ( '"' );

			asked.launch = stock::text ( launch.get ( ), launch.size ( ) );

		}

		state.at.studio = code::projects_solution_path ( asked );

		int64_t began = os::clock_now ( );
		bool loaded = code::live_add ( *state.live, tools, asked, made ) != LIVE_NONE;

		state.built = made.report;
		state.built_took = os::clock_now ( ) - began;
		state.built_fine = loaded;

		if ( !loaded ) {

			out.add ( "the module did not build or load: " ).add ( state.live->problem ).letter ( '\n' );
			code::problems_write ( made.report, out );

			return false;

		}

	}

	world::tags_add_all ( state.game->types, state.opened.tags );

	if ( !state.plan.built )
		world::schedule_build ( state.plan );

	if ( !file )
		return true;

	state.file = stock::text ( file );

	bool exists = os::file_load ( state.file, bytes ) == os::file_error::NONE;

	state.scene = exists ? world::scenes_load ( *state.game, state.set, file, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), why ) : world::scenes_open ( state.set, file );

	if ( state.scene == SCENE_NONE ) {

		out.add ( "cannot read the scene " ).add ( file ).add ( ": " ).add ( why ).letter ( '\n' );

		return false;

	}

	doing_known ( state, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );
	workshop::journal_open ( state.doc, file, *state.game, state.set, state.scene );
	state.at.doc = &state.doc;
	state.adopted = workshop::retaining_words ( *state.game );

	return true;

}

bool program::doing_project ( doing_state& state, const stock::list < stock::text >& arguments, const char* scene, const char* actor, stock::writer& out ) {

	const char* path = option_value ( arguments, "--project" );
	const char* module = option_value ( arguments, "--module" );
	stock::text scene_path;
	stock::text module_path;

	if ( path ) {

		stock::text why;

		if ( !workshop::project_open ( stock::text ( path ), state.opened, why ) ) {

			out.add ( why ).letter ( '\n' );

			return false;

		}

		state.served.open ( workshop::browsing_root ( state.opened ), workshop::project_cache ( state.opened ) );
		scene_path = scene ? stock::text ( scene ) : workshop::project_path ( state.opened, state.opened.scene );
		module_path = module ? stock::text ( module ) : workshop::project_path ( state.opened, state.opened.module );
		scene = scene_path.get ( );
		module = module_path.get ( );
		state.launch = stock::text ( stock::writer ( ).add ( "--editor --project \"" ).add ( code::projects_backslashes ( code::build_absolute ( stock::text ( path ) ) ) ).letter ( '"' ).get ( ) );

	}

	if ( !doing_open ( state, scene, module, actor, out, path ? state.opened.name.get ( ) : nullptr ) )
		return false;

	if ( !path )
		return true;

	state.at.game = &state.opened;
	animation::shelf_root ( workshop::browsing_root ( state.opened ) );
	doing_tables ( state, stock::text ( ) );

	for ( const play::enroll_note& one : state.tables )
		out.add ( doing_table_said ( one ) ).letter ( '\n' );

	return true;

}

bool program::doing_tables ( doing_state& state, const stock::text& only ) {

	state.tables.clear ( );

	return !state.game || state.opened.file.empty ( ) || play::enrolling_load ( *state.game, workshop::browsing_root ( state.opened ), only, state.tables );

}

stock::text program::doing_table_said ( const play::enroll_note& one ) {

	return stock::writer ( ).add ( one.path ).add ( one.words.starts ( "line " ) ? ", " : ": " ).add ( one.words ).add ( one.failed ? "; the rows from before stay" : "" ).take ( );

}

void program::doing_controls ( const doing_state& state, play::play_state& play ) {

	if ( state.opened.actions.empty ( ) )
		return;

	stock::list < uint8_t > bytes;
	stock::text why;
	stock::text path = workshop::project_path ( state.opened, state.opened.actions );

	if ( os::file_load ( path, bytes ) == os::file_error::NONE && play::play_controls ( play, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), why ) )
		return;

	stock::writer note;

	note.add ( "lathe: the action file " ).add ( path ).add ( " was not read" ).add ( why.empty ( ) ? "" : ": " ).add ( why ).letter ( '\n' );
	os::console_error ( note.get ( ), note.size ( ) );

}

bool program::doing_switch ( doing_state& state, const char* file, stock::text& why ) {

	stock::list < uint8_t > bytes;
	stock::text path = stock::path_normalize ( stock::text ( file ? file : "" ) );

	if ( !state.game || !state.at.doc ) {

		why = stock::text ( "no scene is open" );

		return false;

	}

	if ( path == stock::path_normalize ( state.file ) ) {

		why = stock::text ( stock::writer ( ).add ( stock::path_name ( path ) ).add ( " is already open" ).get ( ) );

		return false;

	}

	if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot read " ).add ( path ).get ( ) );

		return false;

	}

	if ( !doing_save ( state, why ) )
		return false;

	uint32_t scene = world::scenes_load ( *state.game, state.set, path.get ( ), reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), why );

	if ( scene == SCENE_NONE )
		return false;

	world::scenes_unload ( *state.game, state.set, state.scene );
	state.scene = scene;
	state.file = path;
	doing_known ( state, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );
	doing_follow ( state );
	workshop::journal_open ( state.doc, path.get ( ), *state.game, state.set, state.scene );
	state.at.doc = &state.doc;
	state.adopted = workshop::retaining_words ( *state.game );

	return true;

}

bool program::doing_opener ( void* given, const char* path, stock::text& why ) {

	return doing_switch ( *static_cast < doing_state* > ( given ), path, why );

}

void program::doing_follow ( doing_state& state ) {

	if ( state.at.intake && !state.at.intake->busy )
		workshop::imports_follow ( state.at.intake->base, *state.game );

}

bool program::doing_save ( doing_state& state, stock::text& why ) {

	if ( !state.at.doc || state.file.empty ( ) || !workshop::journal_dirty ( state.doc ) )
		return true;

	stock::lines_writer saved;

	if ( !doing_adopt ( state, why ) )
		return false;

	if ( state.doc.open )
		return true;

	doing_follow ( state );
	world::scenes_save ( *state.game, state.scene, saved );

	if ( os::file_replace ( state.file, saved.out.get ( ), saved.out.size ( ) ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( state.file ).get ( ) );

		return false;

	}

	doing_known ( state, saved.out.get ( ), saved.out.size ( ) );
	workshop::journal_saved ( state.doc );

	return true;

}

void program::doing_known ( doing_state& state, const char* text, int32_t size ) {

	state.file_text = stock::text ( text, size );
	state.file_problem = stock::text ( );
	os::file_modified ( state.file, state.file_stamp );
	os::file_size ( state.file, state.file_size );

}

bool program::doing_adopt ( doing_state& state, stock::text& why ) {

	stock::list < uint8_t > bytes;
	workshop::adopted_count count;
	stock::text problem;
	bool clean = !workshop::journal_dirty ( state.doc );

	if ( state.doc.open || os::file_load ( state.file, bytes ) != os::file_error::NONE )
		return true;

	stock::text now ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	if ( now == state.file_text )
		return true;

	stock::text base = state.file_text.empty ( ) ? stock::text ( DOING_EMPTY_SCENE ) : state.file_text;

	if ( !workshop::adopting_scene ( state.doc, base, now, count, problem ) ) {

		why = stock::writer ( ).add ( stock::path_name ( state.file ) ).add ( " was changed outside and cannot be read: " ).add ( problem ).add ( ". Nothing is saved over it until it reads again or is deleted" ).take ( );

		return false;

	}

	doing_known ( state, now.get ( ), now.size ( ) );

	if ( clean && count.kept == 0 )
		workshop::journal_saved ( state.doc );

	if ( count.changed == 0 && count.kept == 0 )
		return true;

	stock::writer said;

	said.add ( stock::path_name ( state.file ) ).add ( " was changed outside: took in " ).number ( count.changed ).add ( count.changed == 1 ? " change" : " changes" );

	if ( count.kept > 0 )
		said.add ( ", kept " ).number ( count.kept ).add ( " of yours that it removed or that you had removed" );

	state.adopted = said.take ( );

	return true;

}

bool program::doing_look ( doing_state& state, int64_t now, stock::text& why ) {

	int64_t stamp = 0;
	int64_t size = -1;

	if ( !state.at.doc || state.file.empty ( ) || state.doc.open || ( state.file_checked != 0 && now >= state.file_checked && now - state.file_checked < DOING_LOOK ) )
		return true;

	state.file_checked = now;

	if ( os::file_modified ( state.file, stamp ) != os::file_error::NONE || os::file_size ( state.file, size ) != os::file_error::NONE || ( stamp == state.file_stamp && size == state.file_size ) )
		return true;

	if ( !doing_adopt ( state, why ) ) {

		bool told = why == state.file_problem;

		state.file_problem = why;

		return told;

	}

	state.file_stamp = stamp;
	state.file_size = size;

	return true;

}

void program::doing_close ( doing_state& state ) {

	if ( state.live ) {

		code::live_stop ( *state.live );
		stock::destroy ( state.live );

	}

	if ( state.game )
		stock::destroy ( state.game );

	state.live = nullptr;
	state.game = nullptr;
	state.at.doc = nullptr;

}

void program::doing_reset ( doing_state& state ) {

	doing_close ( state );
	state.plan = world::schedule ( );
	state.doc = workshop::document ( );
	state.file = stock::text ( );
	state.file_text = stock::text ( );
	state.file_problem = stock::text ( );
	state.adopted = stock::text ( );
	state.file_stamp = 0;
	state.file_size = -1;
	state.file_checked = 0;
	state.scene = 0;
	state.opened = workshop::project ( );
	state.served.close ( );
	state.module_folder = stock::text ( );
	state.launch = stock::text ( );
	state.at.game = nullptr;
	state.at.studio = stock::text ( );
	state.at.selection.clear ( );
	state.built = code::problems ( );
	state.built_took = 0;
	state.built_fine = false;

}

stock::text program::doing_line ( const stock::list < stock::text >& arguments, int32_t first ) {

	stock::writer line;

	for ( int32_t i = first; i < arguments.count ( ); i++ ) {

		if ( arguments [ i ] == "--module" || arguments [ i ] == "--project" ) {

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

	return stock::text ( line.get ( ), line.size ( ) );

}

int32_t program::doing_run ( const stock::list < stock::text >& arguments ) {

	stock::writer out;
	const char* file = arguments.count ( ) > 2 ? arguments [ 2 ].get ( ) : nullptr;
	stock::text line = doing_line ( arguments, 3 );

	if ( !file || line.empty ( ) ) {

		out.add ( "usage: lathe do <scene file> <action> [name=value ...] [--module <folder>]\n       lathe tools\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 2;

	}

	doing_state state;
	int32_t result = 1;

	if ( doing_open ( state, file, option_value ( arguments, "--module" ), "command line", out ) ) {

		workshop::action_result done = workshop::actions_command ( state.registry, state.at, line.get ( ) );
		stock::text why;

		if ( done.fine && !doing_save ( state, why ) ) {

			done.fine = false;
			done.message = why;

		}

		out.add ( done.fine ? "" : "refused: " ).add ( done.message );

		if ( !done.value.empty ( ) )
			out.letter ( ' ' ).add ( done.value );

		out.letter ( '\n' );
		result = done.fine ? 0 : 1;

	}

	os::console_write ( out.get ( ), out.size ( ) );
	doing_close ( state );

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