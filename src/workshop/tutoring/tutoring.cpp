#include "workshop/tutoring/tutoring.h"
#include "workshop/docking/docking.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool workshop::tutoring_parse ( const char* letters, int32_t size, const char* name, tutorial& out ) {

	int32_t start = 0;
	bool headed = false;

	out = tutorial ( );
	out.name = stock::text ( name ? name : "" );

	while ( letters && start < size ) {

		int32_t end = start;

		while ( end < size && letters [ end ] != '\n' )
			end++;

		int32_t stop = end > start && letters [ end - 1 ] == '\r' ? end - 1 : end;
		stock::text line ( letters + start, stop - start );

		start = end + 1;

		if ( !headed ) {

			headed = line == "lathe tutorial 1";

			if ( !headed )
				return false;

			continue;

		}

		if ( line.starts ( "title " ) ) {

			out.title = line.part ( 6, line.size ( ) - 6 );

		} else if ( line.starts ( "step " ) ) {

			stock::text rest = line.part ( 5, line.size ( ) - 5 );
			int32_t gap = rest.find ( " " );
			tutorial_step made;

			if ( gap <= 0 )
				return false;

			made.view = rest.part ( 0, gap );
			made.waits = rest.part ( gap + 1, rest.size ( ) - gap - 1 );

			if ( dock_view_find ( made.view.get ( ) ) == DOCK_NONE || made.waits.empty ( ) )
				return false;

			out.steps.push ( stock::move ( made ) );

		} else if ( !line.empty ( ) && !out.steps.empty ( ) ) {

			tutorial_step& last = out.steps.back ( );

			last.words = last.words.empty ( ) ? line : stock::text ( stock::writer ( ).add ( last.words ).letter ( ' ' ).add ( line ).get ( ) );

		}

	}

	return headed && !out.steps.empty ( );

}

const char* workshop::tutoring_built_in ( ) {

	return "lathe tutorial 1\n"
		"title Your first scene\n"
		"step hierarchy entity_create\n"
		"Make an entity: press Create in the tool row, or pick Entity > Create. It appears in the hierarchy.\n"
		"step hierarchy entity_rename\n"
		"Name it: double click its row in the hierarchy, type a name and press Enter.\n"
		"step inspector component_add\n"
		"Give it a look: in the inspector, press Add component and pick Shape 2D.\n"
		"step inspector field_set\n"
		"Change a value: type a new number into one of the inspector's fields and press Enter, or drag across it.\n"
		"step game play_start\n"
		"Play the scene: press Play over the views. Press Stop to go back to the scene as it was.\n";

}

void workshop::tutoring_list ( const action_context& at, stock::list < tutorial >& out ) {

	tutorial built;
	const char* text = tutoring_built_in ( );

	out.clear ( );

	if ( tutoring_parse ( text, stock::length ( text ), TUTORING_BUILT_IN, built ) )
		out.push ( stock::move ( built ) );

	if ( !at.game || at.game->folder.empty ( ) )
		return;

	stock::text folder = stock::path_join ( at.game->folder, TUTORING_FOLDER );
	stock::list < os::folder_entry > entries;

	if ( os::folder_list ( folder, entries ) != os::file_error::NONE )
		return;

	for ( const os::folder_entry& entry : entries ) {

		stock::list < uint8_t > bytes;
		tutorial read;

		if ( entry.folder || !( stock::path_extension ( entry.name ) == TUTORING_KIND ) || os::file_load ( stock::path_join ( folder, entry.name ), bytes ) != os::file_error::NONE )
			continue;

		stock::text stem = stock::path_stem ( entry.name );

		if ( tutoring_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), stem.get ( ), read ) )
			out.push ( stock::move ( read ) );

	}

}

bool workshop::tutoring_find ( const action_context& at, const stock::text& name, tutorial& out ) {

	stock::list < tutorial > all;

	tutoring_list ( at, all );

	for ( tutorial& one : all ) {

		if ( one.name == name ) {

			out = stock::move ( one );

			return true;

		}

	}

	return false;

}

void workshop::tutoring_heard ( tutoring_state& state, const stock::text& action ) {

	if ( !state.active || state.at < 0 || state.at >= state.running.steps.count ( ) || !( state.running.steps [ state.at ].waits == action ) )
		return;

	state.at++;

	if ( state.at >= state.running.steps.count ( ) ) {

		state.active = false;
		state.finished = true;

	}

}

void workshop::tutoring_register ( action_registry& registry ) {

	stock::text why;
	action_definition made;

	made.journaled = false;
	made.needs = 0;
	made.arguments.push ( actions_argument ( "name", argument_kind::TEXT, "The tutorial: first_scene, or a .tutorial file in the project's tutorials folder named without its extension", false, TUTORING_BUILT_IN ) );
	made.name = stock::text ( "tutorial_start" );
	made.title = stock::text ( "Start tutorial" );
	made.description = stock::text ( "Starts a guided walkthrough: each step points at a view and waits for an action to run." );
	made.menu = stock::text ( "Window/Start tutorial" );
	made.keywords = stock::text ( "tutorial guide walkthrough learn help start lesson" );
	made.run = tutoring_start;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.menu = stock::text ( );
	made.name = stock::text ( "tutorial_skip" );
	made.title = stock::text ( "Skip tutorial step" );
	made.description = stock::text ( "Goes on to the tutorial's next step without waiting." );
	made.keywords = stock::text ( "tutorial skip next step" );
	made.run = tutoring_skip;
	actions_register ( registry, made, why );

	made.name = stock::text ( "tutorial_stop" );
	made.title = stock::text ( "Stop tutorial" );
	made.description = stock::text ( "Ends the tutorial." );
	made.keywords = stock::text ( "tutorial stop end quit" );
	made.run = tutoring_stop;
	actions_register ( registry, made, why );

	made.name = stock::text ( "tutorial_list" );
	made.title = stock::text ( "List tutorials" );
	made.description = stock::text ( "Lists the tutorials: the built-in one and the project's own, one per line with its title." );
	made.keywords = stock::text ( "tutorial list" );
	made.run = tutoring_tutorials;
	actions_register ( registry, made, why );

}

bool workshop::tutoring_start ( action_context& at, const action_values& given, action_result& out ) {

	stock::text name ( given.get ( "name" ) && given.get ( "name" ) [ 0 ] ? given.get ( "name" ) : TUTORING_BUILT_IN );
	tutorial found;

	if ( !at.tutoring ) {

		out.message = stock::text ( "there is no editor window here" );

		return false;

	}

	if ( !tutoring_find ( at, name, found ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "there is no tutorial named " ).add ( name ).get ( ) );

		return false;

	}

	at.tutoring->running = stock::move ( found );
	at.tutoring->active = true;
	at.tutoring->finished = false;
	at.tutoring->at = 0;
	at.tutoring->shown = -1;
	out.message = stock::text ( stock::writer ( ).add ( "started the tutorial " ).add ( at.tutoring->running.title ).get ( ) );

	return true;

}

bool workshop::tutoring_skip ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.tutoring || !at.tutoring->active ) {

		out.message = stock::text ( "no tutorial is running" );

		return false;

	}

	tutoring_heard ( *at.tutoring, at.tutoring->running.steps [ at.tutoring->at ].waits );
	out.message = stock::text ( at.tutoring->finished ? "the tutorial is finished" : "on to the next step" );

	return true;

}

bool workshop::tutoring_stop ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.tutoring || !at.tutoring->active ) {

		out.message = stock::text ( "no tutorial is running" );

		return false;

	}

	at.tutoring->active = false;
	at.tutoring->finished = false;
	out.message = stock::text ( "stopped the tutorial" );

	return true;

}

bool workshop::tutoring_tutorials ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < tutorial > all;
	stock::writer value;

	tutoring_list ( at, all );

	for ( int32_t i = 0; i < all.count ( ); i++ )
		value.add ( i > 0 ? "\n" : "" ).add ( all [ i ].name ).add ( ": " ).add ( all [ i ].title );

	out.value = stock::text ( value.get ( ), value.size ( ) );
	out.message = stock::text ( stock::writer ( ).number ( all.count ( ) ).add ( all.count ( ) == 1 ? " tutorial" : " tutorials" ).get ( ) );

	return true;

}