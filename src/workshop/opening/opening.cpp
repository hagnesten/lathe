#include "workshop/opening/opening.h"
#include "workshop/project/project.h"
#include "workshop/hub/hub.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::opening_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "scene_open",
			.title = "Open scene",
			.description = "Saves the open scene and opens another in its place, with an empty undo history.",
			.menu = "Game/Open scene",
			.keywords = "load level switch file",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.journaled = false,
			.run = opening_scene,
			.arguments = { { .name = "path", .tip = "The scene file to open", .required = true } }
		},
		{
			.name = "project_open",
			.title = "Open project",
			.description = "Saves the open project's scene and code files, closes it and opens another project in the same window.",
			.keywords = "load switch project game solution recent",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = opening_project,
			.arguments = { { .name = "path", .tip = "The .project file, or a folder holding one", .required = true } }
		},
		{
			.name = "project_open_pick",
			.title = "Open project",
			.description = "Opens the system's file dialog to pick a .project file and opens it in this window.",
			.menu = "File/Open project",
			.shortcut = "Ctrl+Shift+O",
			.keywords = "load browse dialog project game solution",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = opening_project_pick
		},
		{
			.name = "start_page",
			.title = "Start page",
			.description = "Shows the start page with recent projects, a way to open one from disk and a way to make a new one.",
			.menu = "File/Start page",
			.keywords = "home recent hub welcome new project",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = opening_start_page
		},
		{
			.name = "project_recent",
			.title = "Recent projects",
			.description = "Lists the projects opened lately, pinned ones first, one per line as path, name, opened time in nanoseconds and pinned.",
			.keywords = "history recent projects list mru",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = opening_recent
		},
		{
			.name = "project_pin",
			.title = "Pin project",
			.description = "Pins a recent project to the top of the start page, or unpins it.",
			.keywords = "pin keep favorite recent",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = opening_pin,
			.arguments = {
				{ .name = "path", .tip = "The .project file as the recent list names it", .required = true },
				{ .name = "pinned", .kind = argument_kind::TRUTH, .tip = "true keeps it at the top of the list", .fallback = "true" }
			}
		},
		{
			.name = "project_forget",
			.title = "Remove from recent",
			.description = "Takes a project off the recent list. The project's files stay where they are.",
			.keywords = "remove forget clear recent history",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = opening_forget,
			.arguments = { { .name = "path", .tip = "The .project file, or a folder holding one", .required = true } }
		}
	};

	actions_rows ( registry, rows );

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