#include "tests/bookmarking_tests/bookmarking_tests.h"
#include "tests/shell_tools/shell_tools.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/shell/shell.h"
#include "os/files/folders/folders.h"

void tests::bookmarking_reads_digits_as_bookmarks ( check& report ) {

	int32_t slot = -1;
	bool setting = false;

	report.expect ( workshop::bookmarking_key ( "Ctrl+3", slot, setting ) && slot == 3 && setting, "Ctrl and a digit keeps a bookmark" );
	report.expect ( workshop::bookmarking_key ( "7", slot, setting ) && slot == 7 && !setting, "a digit alone goes to one" );
	report.expect ( !workshop::bookmarking_key ( "Ctrl+Shift+3", slot, setting ) && !workshop::bookmarking_key ( "F1", slot, setting ) && !workshop::bookmarking_key ( "12", slot, setting ), "nothing else is a bookmark key" );

}

void tests::bookmarking_keeps_views_and_goes_back ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	workshop::action_registry& registry = bench.registry;
	workshop::shell later;
	workshop::project game;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "bookmarking", root ) == os::file_error::NONE, "a project folder is made" ) )
		return;

	game.folder = root;
	shell_bench_start ( bench );
	at.game = &game;
	shell_bench_open ( bench );

	made.scene.camera.x = 3.0;
	made.scene.camera.y = 4.0;
	made.scene.camera.scale = 64.0;
	made.scene.orbit.pivot [ 0 ] = 1.0;
	made.scene.orbit.pivot [ 1 ] = 2.0;
	made.scene.orbit.pivot [ 2 ] = 3.0;
	made.scene.orbit.yaw = 0.25f;
	made.scene.orbit.pitch = 0.5f;
	made.scene.orbit.distance = 9.0f;
	report.expect ( workshop::shell_shortcut ( made, "Ctrl+2" ) && made.bookmarks.marks [ 2 ].used, "Ctrl+2 keeps where both scene views look" );

	made.scene.camera.x = -10.0;
	made.scene.camera.scale = 12.0;
	made.scene.orbit.pivot [ 0 ] = 40.0;
	made.scene.orbit.distance = 30.0f;
	report.expect ( workshop::shell_shortcut ( made, "2" ) && made.scene.camera.x == 3.0 && made.scene.camera.y == 4.0 && made.scene.camera.scale == 64.0, "and 2 goes back there in 2D" );
	report.expect ( made.scene.orbit.pivot [ 0 ] == 1.0 && made.scene.orbit.pivot [ 2 ] == 3.0 && made.scene.orbit.yaw == 0.25f && made.scene.orbit.distance == 9.0f, "and in 3D" );
	report.expect ( !workshop::actions_command ( registry, at, "view_bookmark_go slot=5" ).fine, "an empty bookmark is refused with a reason" );

	workshop::shell_start ( later, &bench.doc, bench.registry, bench.at, &bench.font, true );
	later.scene.camera.x = 0.0;
	report.expect ( workshop::actions_command ( registry, at, "view_bookmark_go slot=2" ).fine && later.scene.camera.x == 3.0 && later.scene.orbit.distance == 9.0f, "bookmarks are kept with the project and read back when the editor opens the scene again" );

	workshop::action_result listed = workshop::actions_command ( registry, at, "view_bookmarks" );

	report.expect ( listed.fine && listed.value.starts ( "2: 2D at 3" ) && !workshop::actions_command ( registry, at, "view_bookmark_set slot=12" ).fine, "bookmarks are listed, and only digits are bookmarks" );
	os::folder_remove_tree ( root );

}

void tests::bookmarking_tests ( suite& into ) {

	into.add ( "bookmarking_reads_digits_as_bookmarks", bookmarking_reads_digits_as_bookmarks );
	into.add ( "bookmarking_keeps_views_and_goes_back", bookmarking_keeps_views_and_goes_back );

}