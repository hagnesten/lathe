#include "tests/shell_start_tests/shell_start_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/build_tests/build_tests.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "fonts/builtin/pixel/pixel.h"
#include "stock/strings/writer/writer.h"
#include "workshop/views/start/start.h"
#include "workshop/hub/hub.h"
#include "os/time/clock/clock.h"
#include "os/files/files/files.h"

void tests::shell_start_page_opens_and_makes_projects ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	stock::text root;

	if ( os::folder_temp_make ( "lathe-start", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	workshop::hub_entry one;

	one.name = stock::text ( "One" );
	one.path = stock::text ( "C:/games/one/project/one.project" );
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, nullptr, registry, at, &font, true );
	made.hub = true;
	made.hub_entries.push ( one );
	made.hub_folder = root;
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Open a project" ) && shell_node ( made, gui::node_kind::BUTTON, "Create" ) && !shell_node ( made, gui::node_kind::BUTTON, "Play" ), "with nothing open the editor shows its start page" );

	shell_click ( made, gui::node_kind::TEXT, "One" );
	report.expect ( made.hub_choice == one.path, "a click on a project picks it to open" );

	made.hub_choice = stock::text ( );

	gui::node name;

	if ( !shell_take ( report, shell_hinted ( made, "Name" ), "Name", name ) )
		return;

	shell_frame_at ( made, &name, false );
	shell_frame_at ( made, &name, true );
	shell_frame_at ( made, &name, false );
	made.ui.keys.typed = stock::text ( "Spark" );
	shell_frame_at ( made, &name, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &name, false );
	shell_click ( made, gui::node_kind::BUTTON, "Create" );

	stock::text expected = stock::path_join ( root, "Spark/project/Spark.project" );

	report.expect ( made.hub_name == "Spark" && made.hub_choice == expected && os::file_exists ( expected ), "naming a new project and pressing Create makes it from the starter and picks it" );

	made.hub_choice = stock::text ( );
	shell_click ( made, gui::node_kind::BUTTON, "Create" );
	report.expect ( made.hub_choice.empty ( ) && made.status.find ( "is already there" ) >= 0, "a name already taken is refused" );
	os::folder_remove_tree ( root );

}

void tests::shell_start_page_makes_a_project_on_enter ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	stock::text root;

	if ( os::folder_temp_make ( "lathe-start-enter", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, nullptr, registry, at, &font, true );
	made.hub = true;
	made.hub_folder = root;
	shell_frame_at ( made, nullptr, false );

	gui::node name;

	if ( !shell_take ( report, shell_hinted ( made, "Name" ), "Name", name ) )
		return;

	shell_frame_at ( made, &name, false );
	shell_frame_at ( made, &name, true );
	shell_frame_at ( made, &name, false );
	made.ui.keys.typed = stock::text ( "Glow" );
	shell_frame_at ( made, &name, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &name, false );

	stock::text expected = stock::path_join ( root, "Glow/project/Glow.project" );

	report.expect ( made.hub_name == "Glow" && made.hub_choice == expected && os::file_exists ( expected ), "typing a new project's name and pressing Enter makes it, as Create does" );

	made.hub_choice = stock::text ( );
	shell_frame_at ( made, &name, false );
	shell_frame_at ( made, &name, true );
	shell_frame_at ( made, &name, false );
	made.ui.keys.escape = true;
	shell_frame_at ( made, &name, false );
	report.expect ( made.hub_choice.empty ( ) && made.ui.focus == 0, "Escape only lets go of the field" );
	os::folder_remove_tree ( root );

}

void tests::shell_start_page_groups_searches_and_pins ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	stock::text root;

	if ( os::folder_temp_make ( "lathe-start-recent", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	stock::text recent = stock::path_join ( root, "recent.lines" );
	stock::text kite = stock::path_join ( root, "kite/project/kite.project" );
	stock::text glean = stock::path_join ( root, "glean/project/glean.project" );
	int64_t now = os::calendar_now ( );

	os::folder_create ( stock::path_join ( root, "kite" ) );
	os::folder_create ( stock::path_join ( root, "kite/project" ) );
	os::folder_create ( stock::path_join ( root, "glean" ) );
	os::folder_create ( stock::path_join ( root, "glean/project" ) );
	build_write ( stock::path_join ( root, "kite/project" ), "kite.project", "lathe project 1\nname \"Kite\"\nscene \"kite.scene\"\nmodule \"../module\"\n" );
	build_write ( stock::path_join ( root, "glean/project" ), "glean.project", "lathe project 1\nname \"Glean\"\nscene \"glean.scene\"\nmodule \"../module\"\n" );
	workshop::hub_remember_at ( recent, glean, now - 40 * HUB_DAY );
	workshop::hub_remember_at ( recent, kite, now );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, nullptr, registry, at, &font, true );
	at.recent = recent;
	made.hub = true;
	made.hub_recent = recent;
	made.hub_offset = os::calendar_offset ( );
	made.hub_folder = root;
	workshop::hub_find ( recent, made.hub_entries );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Today" ) && shell_node ( made, gui::node_kind::TEXT, "Older" ) && !shell_node ( made, gui::node_kind::TEXT, "Pinned" ), "recent projects are grouped by when they were opened" );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Kite" ) && shell_node ( made, gui::node_kind::TEXT, "Glean" ) && !shell_node ( made, gui::node_kind::BUTTON, "Pin" ), "each by its name, with no buttons until the pointer is over it" );

	made.hub_search = stock::text ( "kit" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Kite" ) && !shell_node ( made, gui::node_kind::TEXT, "Glean" ), "searching leaves only the matches" );

	made.hub_search = stock::text ( "nothing like it" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "No recent project matches" ) != nullptr, "and says so when none match" );

	made.hub_search = stock::text ( "kit" );
	workshop::views_start_enter ( made );
	report.expect ( made.hub_choice == kite, "Enter opens the first match" );

	made.hub_choice = stock::text ( );
	made.hub_search = stock::path_join ( root, "glean" );
	workshop::views_start_enter ( made );
	report.expect ( made.hub_choice == glean, "or a project's folder typed in full" );

	made.hub_choice = stock::text ( );
	made.hub_search = stock::path_join ( root, "nowhere" );
	workshop::views_start_enter ( made );
	report.expect ( made.hub_choice.empty ( ) && made.status_wrong, "a path with no project is refused" );

	made.hub_search = stock::text ( );
	made.status_wrong = false;
	shell_frame_at ( made, nullptr, false );

	gui::node row;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::TEXT, "Kite" ), "Kite", row ) )
		return;

	shell_frame_at ( made, &row, false );
	shell_frame_at ( made, &row, false );
	report.expect ( shell_node ( made, gui::node_kind::BUTTON, "Pin" ) && shell_node ( made, gui::node_kind::BUTTON, "Remove from list" ), "the pointer over a project shows its pin and remove buttons" );

	shell_click ( made, gui::node_kind::BUTTON, "Pin" );

	stock::list < workshop::hub_recent > kept;

	workshop::hub_read_recent ( recent, kept );
	report.expect ( kept.count ( ) == 2 && kept [ 0 ].path == kite && kept [ 0 ].pinned && made.hub_choice.empty ( ), "pinning keeps it in the recent file without opening it" );

	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Pinned" ) && shell_node ( made, gui::node_kind::BUTTON, "Unpin" ), "it moves under Pinned, with its pin showing" );

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::TEXT, "Glean" ), "Glean", row ) )
		return;

	shell_frame_at ( made, &row, false );
	shell_frame_at ( made, &row, false );
	shell_click ( made, gui::node_kind::BUTTON, "Remove from list" );
	workshop::hub_read_recent ( recent, kept );
	report.expect ( kept.count ( ) == 1 && kept [ 0 ].path == kite && made.hub_entries.count ( ) == 1 && os::file_exists ( glean ), "removing takes it off the list and leaves its files" );

	workshop::project open;
	stock::text why;

	workshop::project_open ( kite, open, why );
	made.doc = &bench.doc;
	at.game = &open;
	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::TEXT, "Back to Kite" );
	report.expect ( !made.hub, "with a project still open the start page goes back to it" );
	at.game = nullptr;
	os::folder_remove_tree ( root );

}

void tests::shell_file_menu_opens_projects ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	stock::list < workshop::menu_entry > entries;
	fonts::face font;
	stock::text root;
	stock::text why;

	if ( os::folder_temp_make ( "lathe-file-menu", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	stock::text recent = stock::path_join ( root, "recent.lines" );
	stock::text kite = stock::path_join ( root, "kite/project/kite.project" );
	stock::text glean = stock::path_join ( root, "glean/project/glean.project" );
	workshop::project open;

	os::folder_create ( stock::path_join ( root, "kite" ) );
	os::folder_create ( stock::path_join ( root, "kite/project" ) );
	os::folder_create ( stock::path_join ( root, "glean" ) );
	os::folder_create ( stock::path_join ( root, "glean/project" ) );
	build_write ( stock::path_join ( root, "kite/project" ), "kite.project", "lathe project 1\nname \"Kite\"\nscene \"kite.scene\"\nmodule \"../module\"\n" );
	build_write ( stock::path_join ( root, "glean/project" ), "glean.project", "lathe project 1\nname \"Glean\"\nscene \"glean.scene\"\nmodule \"../module\"\n" );
	workshop::hub_remember_at ( recent, glean, 1000 );
	workshop::hub_remember_at ( recent, kite, 2000 );
	workshop::actions_builtin ( registry );

	workshop::action_context bare;

	bare.registry = &registry;
	report.expect ( !workshop::actions_command ( registry, bare, "project_open_pick" ).fine && !workshop::actions_command ( registry, bare, "start_page" ).fine, "opening projects needs the editor's window" );
	report.expect ( !workshop::actions_command ( registry, bare, "project_recent" ).fine, "and the recent list needs a recent file" );

	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, nullptr, registry, at, &font, true );
	workshop::project_open ( kite, open, why );
	at.game = &open;
	at.recent = recent;
	made.hub_recent = recent;
	workshop::hub_find ( recent, made.hub_entries );

	stock::list < stock::text > names;

	workshop::shell_menu_names ( made, names );
	report.expect ( !names.empty ( ) && names [ 0 ] == "File", "File is the first menu" );

	workshop::shell_menu_entries ( made, stock::text ( "File" ), entries );

	bool pick = false;
	bool start = false;
	int32_t recents = 0;
	stock::text line;

	for ( const workshop::menu_entry& one : entries ) {

		pick = pick || ( one.words == "Open project" && one.keys == "Ctrl+Shift+O" && one.ready );
		start = start || one.words == "Start page";

		if ( one.line.starts ( "project_open path=" ) ) {

			recents++;
			line = one.line;

		}

	}

	report.expect ( pick && start, "it opens a project from disk and shows the start page" );
	report.expect ( recents == 1 && line.find ( "glean.project" ) >= 0, "and lists recent projects other than the open one" );

	workshop::shell_act ( made, line.get ( ) );
	report.expect ( made.hub_choice == glean, "picking one asks the editor to switch to it" );

	made.hub_choice = stock::text ( );
	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "project_open path=" ).add ( workshop::actions_quoted ( kite ) ).get ( ) ).get ( ) );
	report.expect ( made.hub_choice.empty ( ) && made.status.find ( "already open" ) >= 0, "the open project is not opened again" );

	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "project_open path=" ).add ( workshop::actions_quoted ( stock::path_join ( root, "glean" ) ) ).get ( ) ).get ( ) );
	report.expect ( made.hub_choice == glean, "a folder that holds a project opens it" );

	made.hub_choice = stock::text ( );
	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "project_open path=" ).add ( workshop::actions_quoted ( recent ) ).get ( ) ).get ( ) );
	report.expect ( made.hub_choice.empty ( ) && made.status_wrong, "a file that is not a project is refused" );

	workshop::shell_act ( made, "project_open_pick" );
	workshop::shell_act ( made, "start_page" );
	report.expect ( made.project_asked && made.start_wanted, "the dialog and the start page are asked of the editor" );

	workshop::action_result listed = workshop::actions_command ( registry, at, "project_recent" );

	report.expect ( listed.fine && listed.value.find ( "Kite" ) >= 0 && listed.value.find ( "Glean" ) >= 0 && listed.value.find ( "Kite" ) < listed.value.find ( "Glean" ), "the recent list can be read, newest first" );
	at.game = nullptr;
	os::folder_remove_tree ( root );

}

void tests::shell_start_tests ( suite& into ) {

	into.add ( "shell_start_page_opens_and_makes_projects", shell_start_page_opens_and_makes_projects );
	into.add ( "shell_start_page_makes_a_project_on_enter", shell_start_page_makes_a_project_on_enter );
	into.add ( "shell_start_page_groups_searches_and_pins", shell_start_page_groups_searches_and_pins );
	into.add ( "shell_file_menu_opens_projects", shell_file_menu_opens_projects );

}