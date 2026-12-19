#include "tests/building_tests/building_tests.h"
#include "workshop/building/building.h"

bool tests::building_fake ( void* given, bool fresh, stock::text& why ) {

	building_asked& asked = *static_cast < building_asked* > ( given );

	asked.calls++;
	asked.fresh = fresh;

	if ( asked.refuse )
		why = stock::text ( "the build is refused" );

	return !asked.refuse;

}

void tests::building_actions_ask_the_editor_to_build ( check& report ) {

	workshop::action_registry registry;

	workshop::actions_builtin ( registry );

	const workshop::action_definition* build = workshop::actions_find ( registry, "game_build" );
	const workshop::action_definition* rebuild = workshop::actions_find ( registry, "game_rebuild" );

	report.expect ( build && build->shortcut == "Ctrl+Shift+B" && build->menu == "Game/Build" && ( build->needs & ACTION_NEEDS_PROJECT ) != 0, "Build is an action on Ctrl+Shift+B in the Game menu, for an open project" );
	report.expect ( rebuild && rebuild->menu == "Game/Rebuild all" && !rebuild->journaled, "Rebuild all sits beside it, and neither is an undo step" );

	workshop::action_context at;
	workshop::action_values given;
	workshop::action_result out;
	building_asked asked;

	report.expect ( !workshop::building_build ( at, given, out ) && out.message.find ( "nothing builds" ) >= 0, "with no editor window watching the code, Build says so" );

	at.build = building_fake;
	at.build_given = &asked;
	out = workshop::action_result ( );
	report.expect ( workshop::building_build ( at, given, out ) && asked.calls == 1 && !asked.fresh && out.message == "building the game's code", "Build asks the window's watcher for a build of what changed" );

	out = workshop::action_result ( );
	report.expect ( workshop::building_rebuild ( at, given, out ) && asked.calls == 2 && asked.fresh, "Rebuild all asks for every file again" );

	asked.refuse = true;
	out = workshop::action_result ( );
	report.expect ( !workshop::building_build ( at, given, out ) && out.message == "the build is refused", "a refused build passes its reason on" );

}

void tests::building_tests ( suite& into ) {

	into.add ( "building_actions_ask_the_editor_to_build", building_actions_ask_the_editor_to_build );

}