#include "workshop/building/building.h"

void workshop::building_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "game_build",
			.title = "Build",
			.shape = gui::glyph::CODE,
			.description = "Builds the game's code now, compiling only the files that changed; the new code swaps in as soon as it is built, also while the game plays. Saving a file of the code builds it too.",
			.menu = "Game/Build",
			.shortcut = "Ctrl+Shift+B",
			.keywords = "build compile make code module recompile",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = building_build
		},
		{
			.name = "game_rebuild",
			.title = "Rebuild all",
			.shape = gui::glyph::CODE,
			.description = "Compiles every file of the game's code again, ignoring what earlier builds kept, then swaps the new code in.",
			.menu = "Game/Rebuild all",
			.keywords = "rebuild clean compile all fresh code module",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = building_rebuild
		}
	};

	actions_rows ( registry, rows );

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