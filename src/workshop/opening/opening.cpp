#include "workshop/opening/opening.h"
#include "workshop/project/project.h"
#include "workshop/hub/hub.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::opening_register ( action_registry& registry ) {

	stock::text why;
	stock::list < action_argument > path;
	stock::list < action_argument > project_file;
	stock::list < action_argument > pinning;
	action_definition made;

	path.push ( actions_argument ( "path", argument_kind::TEXT, "The scene file to open", true, nullptr ) );
	made.journaled = false;
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	made.name = stock::text ( "scene_open" );
	made.title = stock::text ( "Open scene" );
	made.description = stock::text ( "Saves the open scene and opens another in its place, with an empty undo history." );
	made.menu = stock::text ( "Game/Open scene" );
	made.keywords = stock::text ( "load level switch file" );
	made.arguments = path;
	made.run = opening_scene;
	actions_register ( registry, made, why );

	project_file.push ( actions_argument ( "path", argument_kind::TEXT, "The .project file, or a folder holding one", true, nullptr ) );
	made.needs = ACTION_NEEDS_WINDOW;
	made.name = stock::text ( "project_open" );
	made.title = stock::text ( "Open project" );
	made.description = stock::text ( "Saves the open project's scene and code files, closes it and opens another project in the same window." );
	made.menu = stock::text ( );
	made.keywords = stock::text ( "load switch project game solution recent" );
	made.arguments = project_file;
	made.run = opening_project;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.name = stock::text ( "project_open_pick" );
	made.title = stock::text ( "Open project" );
	made.description = stock::text ( "Opens the system's file dialog to pick a .project file and opens it in this window." );
	made.menu = stock::text ( "File/Open project" );
	made.shortcut = stock::text ( "Ctrl+Shift+O" );
	made.keywords = stock::text ( "load browse dialog project game solution" );
	made.run = opening_project_pick;
	actions_register ( registry, made, why );

	made.name = stock::text ( "start_page" );
	made.title = stock::text ( "Start page" );
	made.description = stock::text ( "Shows the start page with recent projects, a way to open one from disk and a way to make a new one." );
	made.menu = stock::text ( "File/Start page" );
	made.shortcut = stock::text ( );
	made.keywords = stock::text ( "home recent hub welcome new project" );
	made.run = opening_start_page;
	actions_register ( registry, made, why );

	made.name = stock::text ( "project_recent" );
	made.title = stock::text ( "Recent projects" );
	made.description = stock::text ( "Lists the projects opened lately, pinned ones first, one per line as path, name, opened time in nanoseconds and pinned." );
	made.menu = stock::text ( );
	made.keywords = stock::text ( "history recent projects list mru" );
	made.run = opening_recent;
	actions_register ( registry, made, why );

	pinning.push ( actions_argument ( "path", argument_kind::TEXT, "The .project file as the recent list names it", true, nullptr ) );
	pinning.push ( actions_argument ( "pinned", argument_kind::TRUTH, "true keeps it at the top of the list", false, "true" ) );
	made.name = stock::text ( "project_pin" );
	made.title = stock::text ( "Pin project" );
	made.description = stock::text ( "Pins a recent project to the top of the start page, or unpins it." );
	made.keywords = stock::text ( "pin keep favorite recent" );
	made.arguments = pinning;
	made.run = opening_pin;
	actions_register ( registry, made, why );

	made.name = stock::text ( "project_forget" );
	made.title = stock::text ( "Remove from recent" );
	made.description = stock::text ( "Takes a project off the recent list. The project's files stay where they are." );
	made.keywords = stock::text ( "remove forget clear recent history" );
	made.arguments = project_file;
	made.run = opening_forget;
	actions_register ( registry, made, why );

}

bool workshop::opening_scene ( action_context& at, const action_values& given, action_result& out ) {

	const char* path = given.get ( "path" );

	if ( !at.opener ) {

		out.message = stock::text ( "scenes can be opened in the editor and over MCP, not here" );

		return false;

	}

	if ( !path || !stock::text ( path ).ends ( ".scene" ) ) {

		out.message = stock::text ( "only a .scene file can be opened as a scene" );

		return false;

	}

	if ( !at.opener ( at.opener_given, path, out.message ) )
		return false;

	at.selection.clear ( );
	out.message = stock::text ( stock::writer ( ).add ( "opened " ).add ( stock::path_name ( stock::text ( path ) ) ).get ( ) );

	return true;

}

bool workshop::opening_project ( action_context& at, const action_values& given, action_result& out ) {

	stock::text file;
	project found;

	if ( !at.project_wanted ) {

		out.message = stock::text ( "projects open in the editor's window" );

		return false;

	}

	if ( !project_locate ( stock::text ( given.get ( "path" ) ), file, out.message ) || !project_open ( file, found, out.message ) )
		return false;

	if ( at.game && found.file == at.game->file ) {

		out.message = stock::text ( stock::writer ( ).add ( found.name ).add ( " is already open" ).get ( ) );

		return false;

	}

	*at.project_wanted = found.file;
	out.value = found.file;
	out.message = stock::text ( stock::writer ( ).add ( "opening " ).add ( found.name ).get ( ) );

	return true;

}

bool workshop::opening_project_pick ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.project_asked ) {

		out.message = stock::text ( "there is no window to open the file dialog from" );

		return false;

	}

	*at.project_asked = true;
	out.message = stock::text ( "picking a project to open" );

	return true;

}

bool workshop::opening_start_page ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.start_wanted ) {

		out.message = stock::text ( "the start page is part of the editor's window" );

		return false;

	}

	*at.start_wanted = true;
	out.message = stock::text ( "showing the start page" );

	return true;

}

bool workshop::opening_recent ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < hub_entry > entries;
	stock::writer lines;

	if ( at.recent.empty ( ) ) {

		out.message = stock::text ( "there is no recent list here" );

		return false;

	}

	hub_find ( at.recent, entries );

	for ( const hub_entry& one : entries )
		lines.add ( one.path ).letter ( '\t' ).add ( one.name ).letter ( '\t' ).number ( one.opened ).letter ( '\t' ).add ( one.pinned ? "pinned" : "" ).letter ( '\n' );

	out.value = stock::text ( lines.get ( ), lines.size ( ) );
	out.message = stock::text ( stock::writer ( ).number ( entries.count ( ) ).add ( entries.count ( ) == 1 ? " recent project" : " recent projects" ).get ( ) );

	return true;

}

bool workshop::opening_pin ( action_context& at, const action_values& given, action_result& out ) {

	const char* said = given.get ( "pinned" );
	bool pinned = !said || !said [ 0 ] || stock::text ( said ) == "true";
	stock::text path ( given.get ( "path" ) );

	if ( at.recent.empty ( ) || !hub_pin ( at.recent, path, pinned ) ) {

		out.message = stock::text ( stock::writer ( ).add ( path ).add ( " is not on the recent list" ).get ( ) );

		return false;

	}

	out.message = stock::text ( stock::writer ( ).add ( pinned ? "pinned " : "unpinned " ).add ( stock::path_name ( path ) ).get ( ) );

	return true;

}

bool workshop::opening_forget ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path ( given.get ( "path" ) );

	if ( at.recent.empty ( ) || !hub_forget ( at.recent, path ) ) {

		out.message = stock::text ( stock::writer ( ).add ( path ).add ( " is not on the recent list" ).get ( ) );

		return false;

	}

	out.message = stock::text ( stock::writer ( ).add ( "removed " ).add ( stock::path_name ( path ) ).add ( " from the recent list" ).get ( ) );

	return true;

}