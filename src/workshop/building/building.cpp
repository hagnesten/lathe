#include "workshop/building/building.h"

void workshop::building_register ( action_registry& registry ) {

	action_definition made;
	stock::text why;

	made.journaled = false;
	made.needs = ACTION_NEEDS_PROJECT;
	made.name = stock::text ( "game_build" );
	made.title = stock::text ( "Build" );
	made.description = stock::text ( "Builds the game's code now, compiling only the files that changed; the new code swaps in as soon as it is built, also while the game plays. Saving a file of the code builds it too." );
	made.menu = stock::text ( "Game/Build" );
	made.keywords = stock::text ( "build compile make code module recompile" );
	made.shortcut = stock::text ( "Ctrl+Shift+B" );
	made.run = building_build;
	actions_register ( registry, made, why );

	made.shortcut = stock::text ( );
	made.name = stock::text ( "game_rebuild" );
	made.title = stock::text ( "Rebuild all" );
	made.description = stock::text ( "Compiles every file of the game's code again, ignoring what earlier builds kept, then swaps the new code in." );
	made.menu = stock::text ( "Game/Rebuild all" );
	made.keywords = stock::text ( "rebuild clean compile all fresh code module" );
	made.run = building_rebuild;
	actions_register ( registry, made, why );

}

bool workshop::building_ask ( action_context& at, bool fresh, action_result& out ) {

	stock::text why;

	if ( !at.build ) {

		out.message = stock::text ( "nothing builds the game's code here; open the project in the editor's window" );

		return false;

	}

	if ( !at.build ( at.build_given, fresh, why ) ) {

		out.message = why;

		return false;

	}

	out.message = stock::text ( fresh ? "rebuilding all of the game's code" : "building the game's code" );

	return true;

}

bool workshop::building_build ( action_context& at, const action_values& given, action_result& out ) {

	return building_ask ( at, false, out );

}

bool workshop::building_rebuild ( action_context& at, const action_values& given, action_result& out ) {

	return building_ask ( at, true, out );

}