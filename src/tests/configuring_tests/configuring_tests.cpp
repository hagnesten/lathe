#include "tests/configuring_tests/configuring_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/actions/actions.h"
#include "workshop/editors/editors.h"
#include "workshop/shell/shell.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::configuring_sets_editor_settings ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	workshop::action_registry& registry = bench.registry;

	shell_bench_start ( bench );
	shell_bench_open ( bench );

	report.expect ( workshop::actions_command ( registry, at, "zoom_set percent=150" ).fine && made.zoom == 1.5f, "zoom_set sizes the interface" );
	report.expect ( !workshop::actions_command ( registry, at, "zoom_set percent=300" ).fine && !workshop::actions_command ( registry, at, "zoom_set percent=10" ).fine && made.zoom == 1.5f, "only from 50 to 200 percent" );
	report.expect ( workshop::actions_command ( registry, at, "code_checking checking=off" ).fine && made.check_off, "checking code while typing can be turned off" );
	report.expect ( workshop::actions_command ( registry, at, "code_checking checking=on" ).fine && !made.check_off, "and on again" );
	report.expect ( workshop::actions_command ( registry, at, "code_editor_use editor=vscode" ).fine && made.code_editor == EDITORS_CODE && !workshop::actions_command ( registry, at, "code_editor_use editor=notepad" ).fine && made.code_editor == EDITORS_CODE, "the program that opens code can be picked from those Lathe knows" );
	report.expect ( workshop::actions_command ( registry, at, "settings_show" ).fine && workshop::dock_is_shown ( made.layout, static_cast < int32_t > ( workshop::dock_view::SETTINGS ) ), "settings_show shows the Settings view" );

	workshop::action_context bare;

	report.expect ( !workshop::actions_command ( registry, bare, "settings_show" ).fine && !workshop::actions_command ( registry, bare, "zoom_set percent=100" ).fine, "they need the editor's window" );

}

void tests::configuring_changes_project_settings ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;
	stock::text root;
	stock::text why;

	if ( os::folder_temp_make ( "lathe-settings", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	stock::text file = stock::path_join ( root, "game.lathe" );

	build_write ( root, "game.lathe", "lathe project 1\nname \"Kite\"\nscene \"kite.scene\"\nmodule \"../module\"\nwindow 1280 720\n" );
	workshop::project_open ( file, game, why );
	workshop::actions_builtin ( registry );
	at.game = &game;

	workshop::action_result wide = workshop::actions_command ( registry, at, "project_set field=width value=1920" );
	workshop::project read;

	workshop::project_open ( file, read, why );
	report.expect ( wide.fine && read.width == 1920 && read.height == 720 && read.name == "Kite", wide.message.get ( ) );
	report.same ( game.width, 1920, "and the open project has it at once" );
	report.expect ( !read.windowed && workshop::actions_command ( registry, at, "project_set field=screen value=window" ).fine && workshop::project_open ( file, read, why ) && read.windowed && game.windowed, "a game may start in a window" );
	report.expect ( workshop::actions_command ( registry, at, "project_set field=screen value=full" ).fine && workshop::project_open ( file, read, why ) && !read.windowed, "or on the full screen" );
	report.expect ( !workshop::actions_command ( registry, at, "project_set field=screen value=half" ).fine, "and nothing between" );
	report.expect ( workshop::actions_command ( registry, at, "project_set field=players value=2" ).fine && workshop::project_open ( file, read, why ) && read.players == 2 && game.players == 2, "so has the number of players Play starts" );
	report.expect ( workshop::actions_command ( registry, at, "project_set field=rewind_most value=200" ).fine && workshop::project_open ( file, read, why ) && read.online.rewind == 200.0 && game.online.rewind == 200.0, "and a network setting" );
	report.expect ( workshop::actions_command ( registry, at, "project_set field=compiler value=lathe" ).fine && workshop::project_open ( file, read, why ) && read.compiler == code::build_compiler::LATHE, "the compiler is chosen" );
	report.expect ( workshop::actions_command ( registry, at, "project_set field=pictures value=best" ).fine && workshop::project_open ( file, read, why ) && read.pictures == graphics::pack_care::BEST, "and how pictures are packed" );
	report.expect ( workshop::actions_command ( registry, at, "project_set field=actions value=\"kite.actions\"" ).fine && workshop::project_open ( file, read, why ) && read.actions == "kite.actions", "and the action file named" );

	stock::list < uint8_t > before;

	os::file_load ( file, before );

	const char* refused [ 8 ] = { "project_set field=rewind_most value=2000", "project_set field=width value=wide", "project_set field=width value=4", "project_set field=compiler value=gcc", "project_set field=pictures value=fine", "project_set field=name value=\"a/b\"", "project_set field=scene value=\"\"", "project_set field=color value=red" };
	int32_t count = 0;

	for ( const char* line : refused )
		count += workshop::actions_command ( registry, at, line ).fine ? 0 : 1;

	stock::list < uint8_t > after;

	os::file_load ( file, after );
	report.same ( count, 8, "a setting that would break the project is refused" );
	report.expect ( before.count ( ) == after.count ( ), "and the file is left as it was" );

	workshop::action_context bare;

	report.expect ( !workshop::actions_command ( registry, bare, "project_set field=width value=800" ).fine, "it needs an open project" );
	os::folder_remove_tree ( root );

}

void tests::configuring_view_shows_both_pages ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	workshop::project game;
	stock::text root;
	stock::text why;

	if ( os::folder_temp_make ( "lathe-settings-view", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	build_write ( root, "game.lathe", "lathe project 1\nname \"Kite\"\nscene \"kite.scene\"\nmodule \"../module\"\nwindow 1280 720\n" );
	workshop::project_open ( stock::path_join ( root, "game.lathe" ), game, why );
	shell_bench_start ( bench );
	at.game = &game;
	shell_bench_open ( bench );
	workshop::shell_act ( made, "settings_show" );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Theme" ) && shell_node ( made, gui::node_kind::TEXT, "Interface size" ) && shell_node ( made, gui::node_kind::TEXT, "Check code while typing" ), "the Editor page lists the editor's settings" );
	report.expect ( !made.stats_shown && !made.check_off, "and showing it changes nothing" );

	gui::node theme;
	gui::node stats;
	gui::node check;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::TEXT, "Theme" ), "the theme setting", theme ) || !shell_take ( report, shell_node ( made, gui::node_kind::TEXT, "Show stats" ), "the stats setting", stats ) )
		return;

	shell_scroll_to ( made, theme.x, stats.y, theme.y );

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::CHECK, nullptr ), "a check box", check ) )
		return;

	shell_frame_at ( made, &check, false );
	shell_frame_at ( made, &check, true );
	shell_frame_at ( made, &check, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.stats_shown && !made.check_off && made.log.back ( ).starts ( "game_stats shown=on" ), "a box there runs its action" );

	shell_click ( made, gui::node_kind::TAB, "Project" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.settings_page == 1 && shell_node ( made, gui::node_kind::TEXT, "Window width" ) && shell_field ( made, "Kite" ) && shell_field ( made, "1280" ), "the Project page shows the project's settings in fields" );

	shell_click ( made, gui::node_kind::BUTTON, "Browse..." );
	report.expect ( made.settings_browse == "scene", "a path has a Browse button for the system's file dialog" );
	made.settings_browse = stock::text ( );
	workshop::shell_act ( made, "settings_show page=project row=\"Intro films\"" );

	for ( int32_t i = 0; i < 4; i++ )
		shell_frame_at ( made, nullptr, false );

	gui::node sought;

	if ( shell_take ( report, shell_node ( made, gui::node_kind::TEXT, "Intro films" ), "the heading asked for", sought ) )
		report.expect ( made.settings_row.empty ( ) && sought.y > 0.0f && sought.y < 700.0f, stock::writer ( ).add ( "a setting named is scrolled to, at " ).real ( sought.y ).take ( ).get ( ) );

	workshop::shell_act ( made, "settings_show page=project row=Nowhere" );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.settings_row.empty ( ) && made.log.back ( ).starts ( "No setting on this page starts with Nowhere" ), "and one that is not there is said to be missing" );
	at.game = nullptr;
	os::folder_remove_tree ( root );

}

void tests::configuring_tests ( suite& into ) {

	into.add ( "configuring_sets_editor_settings", configuring_sets_editor_settings );
	into.add ( "configuring_changes_project_settings", configuring_changes_project_settings );
	into.add ( "configuring_view_shows_both_pages", configuring_view_shows_both_pages );

}