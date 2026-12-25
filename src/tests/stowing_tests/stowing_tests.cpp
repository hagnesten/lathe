#include "tests/stowing_tests/stowing_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/kits/kits.h"
#include "workshop/shell/shell.h"
#include "workshop/stowing/stowing.h"

void tests::stowing_saves_a_project_and_makes_another ( check& report ) {

	stock::text root;
	stock::text path;
	stock::text why;
	workshop::project kite;
	workshop::project crow;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::list < workshop::stowed_starter > found;

	if ( !report.expect ( os::folder_temp_make ( "lathe-stowing", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text home = stock::path_join ( root, "Kite" );
	stock::text starters = stock::path_join ( root, STOWING_FOLDER );

	report.expect ( workshop::starter_make ( root, stock::text ( "Kite" ), path, why, workshop::kits_find ( stock::text ( "platformer" ) ) ), why.get ( ) );
	os::folder_create ( stock::path_join ( home, "project/art" ) );
	os::folder_create ( stock::path_join ( home, "project/build" ) );
	os::folder_create ( stock::path_join ( home, "module/.git" ) );
	build_write ( home, "project/art/note.txt", "a file of the game" );
	build_write ( home, "project/build/big.bin", "made by a build" );
	build_write ( home, "module/.git/config", "version control" );
	report.expect ( workshop::project_open ( path, kite, why ), why.get ( ) );
	kite.players = 2;

	workshop::actions_builtin ( registry );
	at.game = &kite;

	workshop::action_result saved = workshop::actions_command ( registry, at, stock::writer ( ).add ( "starter_save name=\"Side view\" folder=\"" ).add ( root ).add ( "\"" ).get ( ) );

	report.expect ( saved.fine, saved.message.get ( ) );
	workshop::stowing_list ( starters, found );

	if ( report.expect ( found.count ( ) == 1 && found [ 0 ].name == "Side view", "the starter is listed under its name" ) ) {

		report.expect ( os::file_exists ( stock::path_join ( found [ 0 ].folder, "project/art/note.txt" ) ) && os::file_exists ( stock::path_join ( found [ 0 ].folder, "module/rules/rules.cpp" ) ), "it holds the game's files and code" );
		report.expect ( !os::file_exists ( stock::path_join ( found [ 0 ].folder, "project/build" ) ) && !os::file_exists ( stock::path_join ( found [ 0 ].folder, "module/.git" ) ), "but no build output or version control" );
		report.expect ( workshop::stowing_make ( found [ 0 ], root, stock::text ( "Crow" ), path, why ), why.get ( ) );
		report.expect ( path == stock::path_join ( root, "Crow/project/Crow.lathe" ) && workshop::project_open ( path, crow, why ), why.get ( ) );
		report.expect ( crow.name == "Crow" && crow.players == 2 && crow.scene == kite.scene, "the new project has its own name and the settings of the one it came from" );
		report.expect ( os::file_exists ( workshop::project_path ( crow, crow.scene ) ) && os::file_exists ( stock::path_join ( workshop::project_path ( crow, crow.module ), "rules/rules.cpp" ) ), "and finds its scene and its code" );
		report.expect ( !os::file_exists ( stock::path_join ( root, "Crow/project/Side view.lathe" ) ), "with one project file" );

	}

	report.expect ( workshop::project_open ( stock::path_join ( home, "project/Kite.lathe" ), crow, why ) && crow.name == "Kite", "the project it was saved from stays as it was" );
	os::folder_remove_tree ( root );

}

void tests::stowing_refuses_bad_and_taken_names ( check& report ) {

	stock::text root;
	stock::text path;
	stock::text why;
	workshop::project kite;

	if ( !report.expect ( os::folder_temp_make ( "lathe-stowing-names", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text starters = stock::path_join ( root, STOWING_FOLDER );

	report.expect ( workshop::starter_make ( root, stock::text ( "Kite" ), path, why ) && workshop::project_open ( path, kite, why ), why.get ( ) );
	os::folder_create ( starters );
	report.expect ( !workshop::stowing_save ( kite, starters, stock::text ( "../out" ), why ) && !os::file_exists ( stock::path_join ( root, "out" ) ), "a name that leads out of the folder is refused" );
	report.expect ( workshop::stowing_save ( kite, starters, stock::text ( "Base" ), why ), why.get ( ) );
	report.expect ( !workshop::stowing_save ( kite, starters, stock::text ( "Base" ), why ) && why.find ( "already there" ) >= 0, "a starter is never written over" );
	os::folder_remove_tree ( root );

}

void tests::stowing_shows_on_the_start_page ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	workshop::project kite;
	stock::list < uint8_t > bytes;
	fonts::face font;
	stock::text root;
	stock::text path;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-stowing-page", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text starters = stock::path_join ( root, STOWING_FOLDER );

	report.expect ( workshop::starter_make ( root, stock::text ( "Kite" ), path, why ) && workshop::project_open ( path, kite, why ), why.get ( ) );
	os::folder_create ( starters );

	for ( int32_t i = 0; i < 5; i++ )
		report.expect ( workshop::stowing_save ( kite, starters, stock::writer ( ).add ( "Base " ).number ( i ).take ( ), why ), why.get ( ) );

	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, nullptr, registry, at, &font, true );
	made.hub = true;
	made.hub_folder = root;
	made.hub_name = stock::text ( "Wren" );
	workshop::stowing_list ( starters, made.hub_starters );
	shell_frame_at ( made, nullptr, false );

	const gui::node* create = shell_node ( made, gui::node_kind::BUTTON, "Create" );
	const gui::node* first = shell_node ( made, gui::node_kind::TEXT, "First person" );

	if ( !report.expect ( shell_node ( made, gui::node_kind::TEXT, "Your starters" ) && first && create && create->y + create->height < made.ui.height, "they are listed under a heading, with Create still in view" ) )
		return;

	gui::pointer_state pointer;

	pointer.x = first->x + 4.0f;
	pointer.y = first->y + 4.0f;
	pointer.inside = true;
	pointer.wheel = -20.0f;
	workshop::shell_frame ( made, 1280.0f, 720.0f, pointer );
	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::TEXT, "Base 1" );
	report.same ( made.hub_kit, KITS_COUNT + 1, "a click picks one" );
	shell_click ( made, gui::node_kind::BUTTON, "Create" );

	stock::text expected = stock::path_join ( root, "Wren/project/Wren.lathe" );

	report.expect ( made.hub_choice == expected && os::file_exists ( expected ), made.status.get ( ) );
	os::folder_remove_tree ( root );

}

void tests::stowing_tests ( suite& into ) {

	into.add ( "stowing_saves_a_project_and_makes_another", stowing_saves_a_project_and_makes_another );
	into.add ( "stowing_refuses_bad_and_taken_names", stowing_refuses_bad_and_taken_names );
	into.add ( "stowing_shows_on_the_start_page", stowing_shows_on_the_start_page );

}