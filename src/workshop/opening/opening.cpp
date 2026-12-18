#include "workshop/opening/opening.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::opening_register ( action_registry& registry ) {

	stock::text why;
	stock::list < action_argument > path;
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