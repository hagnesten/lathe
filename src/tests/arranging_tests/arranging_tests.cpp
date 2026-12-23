#include "tests/arranging_tests/arranging_tests.h"
#include "tests/docking_tests/docking_tests.h"
#include "workshop/keying/keying.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"

void tests::arranging_moves_shows_and_closes_views ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::dock_layout layout;

	workshop::actions_builtin ( registry );

	workshop::action_result refused = workshop::actions_command ( registry, at, "view_show view=console" );

	report.expect ( !refused.fine && refused.message.find ( "lathe --editor" ) >= 0, "without the editor's window there are no views to arrange" );

	workshop::dock_workspace_2d ( layout );
	at.layout = &layout;

	workshop::action_result moved = workshop::actions_command ( registry, at, "view_move view=console to=hierarchy side=bottom" );
	int32_t console = docking_group_of ( layout, workshop::dock_view::CONSOLE );

	report.expect ( moved.fine && moved.message == "moved Console to the bottom of Hierarchy" && console != docking_group_of ( layout, workshop::dock_view::HIERARCHY ) && !layout.parts [ layout.parts [ console ].parent ].across, moved.message.get ( ) );

	workshop::action_result closed = workshop::actions_command ( registry, at, "view_close view=console" );

	report.expect ( closed.fine && docking_group_of ( layout, workshop::dock_view::CONSOLE ) == DOCK_NONE && workshop::dock_open_count ( layout ) == DOCK_VIEWS - 34, "view_close closes it" );

	workshop::action_result nowhere = workshop::actions_command ( registry, at, "view_move view=scene to=console" );

	report.expect ( !nowhere.fine && nowhere.message == "Console is closed; show it first", "a view cannot be docked beside a closed one" );

	workshop::action_result shown = workshop::actions_command ( registry, at, "view_show view=console" );

	report.expect ( shown.fine && workshop::dock_is_shown ( layout, static_cast < int32_t > ( workshop::dock_view::CONSOLE ) ) && docking_group_of ( layout, workshop::dock_view::CONSOLE ) == docking_group_of ( layout, workshop::dock_view::SCENE ), "view_show opens it again beside the scene" );

	workshop::action_result unknown = workshop::actions_command ( registry, at, "view_show view=attic" );
	workshop::action_result sideways = workshop::actions_command ( registry, at, "view_move view=game to=scene side=sideways" );

	report.expect ( !unknown.fine && !sideways.fine, "a view or side that does not exist is refused before anything moves" );

}

void tests::arranging_saves_and_uses_workspaces ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::dock_layout layout;
	stock::text root;

	if ( os::folder_temp_make ( "lathe-workspaces", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	workshop::actions_builtin ( registry );
	workshop::dock_workspace_2d ( layout );
	at.layout = &layout;

	workshop::action_result nowhere = workshop::actions_command ( registry, at, "workspace_save name=Mine" );

	report.expect ( !nowhere.fine && nowhere.message.find ( "no folder" ) >= 0, "with no folder for workspaces, saving is refused" );

	at.workspaces = stock::path_join ( root, "workspaces" );
	workshop::actions_command ( registry, at, "view_move view=game to=scene side=right" );

	workshop::dock_layout arranged = layout;
	workshop::action_result saved = workshop::actions_command ( registry, at, "workspace_save name=Mine" );

	report.expect ( saved.fine && os::file_exists ( stock::path_join ( at.workspaces, "Mine.workspace" ) ) && layout.name == "Mine", saved.message.get ( ) );
	report.expect ( !workshop::actions_command ( registry, at, "workspace_save name=2D" ).fine && !workshop::actions_command ( registry, at, "workspace_save name=../out" ).fine, "a built-in name or one that is not a plain file name is refused" );

	workshop::action_result last = workshop::actions_command ( registry, at, "workspace_save name=last" );

	report.expect ( !last.fine && !workshop::actions_command ( registry, at, "workspace_save name=Last" ).fine && !os::file_exists ( stock::path_join ( at.workspaces, "last.workspace" ) ) && layout.name == "Mine", "last is refused in any case, since the window keeps its own arrangement under that name and would write over it" );

	workshop::action_result code = workshop::actions_command ( registry, at, "workspace_use name=Code" );

	report.expect ( code.fine && layout.name == "Code" && docking_group_of ( layout, workshop::dock_view::CONSOLE ) != docking_group_of ( layout, workshop::dock_view::CODE ), "workspace_use switches to a built-in workspace" );

	workshop::action_result mine = workshop::actions_command ( registry, at, "workspace_use name=Mine" );

	arranged.name = stock::text ( "Mine" );
	report.expect ( mine.fine && workshop::dock_same ( layout, arranged ), "and back to a saved one, arranged as it was saved" );

	workshop::action_result missing = workshop::actions_command ( registry, at, "workspace_use name=Gone" );

	report.expect ( !missing.fine && missing.message == "there is no workspace Gone" && workshop::dock_same ( layout, arranged ), "a workspace that does not exist leaves the views as they are" );
	os::folder_remove_tree ( root );

}

void tests::arranging_zooms_the_interface ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::dock_layout layout;
	float zoom = 1.0f;

	workshop::actions_builtin ( registry );
	report.expect ( !workshop::actions_command ( registry, at, "zoom_in" ).fine, "without the editor's window there is nothing to zoom" );

	workshop::dock_workspace_2d ( layout );
	at.layout = &layout;
	at.zoom = &zoom;

	workshop::action_result larger = workshop::actions_command ( registry, at, "zoom_in" );

	report.expect ( larger.fine && zoom == 1.1f && larger.message == "zoom 110%", "zoom_in takes the interface one step larger" );

	for ( int32_t i = 0; i < 20; i++ )
		workshop::actions_command ( registry, at, "zoom_in" );

	report.expect ( zoom == 2.0f, "up to twice its size" );

	for ( int32_t i = 0; i < 20; i++ )
		workshop::actions_command ( registry, at, "zoom_out" );

	report.expect ( zoom == 0.5f, "and zoom_out down to half" );

	workshop::action_result back = workshop::actions_command ( registry, at, "zoom_reset" );

	report.expect ( back.fine && zoom == 1.0f && back.message == "zoom 100%", "zoom_reset puts it back at its own size" );
	report.expect ( workshop::actions_find ( registry, "zoom_in" )->shortcut == "Ctrl+=" && workshop::actions_find ( registry, "zoom_out" )->shortcut == "Ctrl+-" && workshop::actions_find ( registry, "zoom_reset" )->shortcut == "Ctrl+0", "on Ctrl and =, - and 0" );
	report.expect ( workshop::keying_alias ( "Ctrl+Shift+=" ) == "Ctrl+=" && workshop::keying_alias ( "Ctrl+Numpad +" ) == "Ctrl+=" && workshop::keying_alias ( "Ctrl+Numpad -" ) == "Ctrl+-" && workshop::keying_alias ( "Ctrl+Numpad 0" ) == "Ctrl+0" && workshop::keying_alias ( "Ctrl+Z" ) == "Ctrl+Z", "and the plus key and the number pad's keys count as the same" );

}

void tests::arranging_undoes_and_resets_the_panels ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::dock_layout layout;
	workshop::dock_layout first;
	workshop::dock_past past;
	workshop::document doc;

	workshop::actions_builtin ( registry );
	workshop::dock_workspace_2d ( layout );
	workshop::dock_workspace_2d ( first );
	at.layout = &layout;
	at.layout_past = &past;
	at.doc = &doc;
	workshop::actions_command ( registry, at, "view_move view=console to=hierarchy side=bottom" );

	workshop::dock_layout moved = layout;

	workshop::actions_command ( registry, at, "view_close view=console" );

	workshop::dock_layout closed = layout;

	report.expect ( workshop::actions_command ( registry, at, "edit_undo" ).fine && workshop::dock_same ( layout, moved ), "undo opens a closed panel again where it was" );
	report.expect ( workshop::actions_command ( registry, at, "edit_undo" ).fine && workshop::dock_same ( layout, first ), "and then puts a moved one back" );
	report.expect ( !workshop::actions_command ( registry, at, "edit_undo" ).fine, "after which nothing is left to undo" );
	workshop::actions_command ( registry, at, "edit_redo" );
	report.expect ( workshop::dock_same ( layout, moved ) && workshop::actions_command ( registry, at, "edit_redo" ).fine && workshop::dock_same ( layout, closed ), "redo does both again in order" );

	doc.at = 1;
	report.expect ( !workshop::retracing_undoes ( &past, &doc ), "a scene edit made after the panels moved is undone before them" );
	doc.at = 0;
	report.expect ( workshop::retracing_undoes ( &past, &doc ), "and the panels come next" );

	workshop::action_result reset = workshop::actions_command ( registry, at, "layout_reset" );

	report.expect ( reset.fine && workshop::dock_same ( layout, first ), "layout_reset puts every panel back where it started" );
	report.expect ( workshop::actions_command ( registry, at, "edit_undo" ).fine && workshop::dock_same ( layout, closed ), "and undo takes the reset back" );
	report.expect ( workshop::actions_find ( registry, "layout_reset" )->menu == "Window/Reset layout", "from the Window menu" );

}

void tests::arranging_tests ( suite& into ) {

	into.add ( "arranging_moves_shows_and_closes_views", arranging_moves_shows_and_closes_views );
	into.add ( "arranging_saves_and_uses_workspaces", arranging_saves_and_uses_workspaces );
	into.add ( "arranging_zooms_the_interface", arranging_zooms_the_interface );
	into.add ( "arranging_undoes_and_resets_the_panels", arranging_undoes_and_resets_the_panels );

}