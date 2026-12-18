#include "tests/project_tests/project_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/actions/actions.h"
#include "workshop/shell/shell.h"
#include "ship/player/player.h"
#include "ship/bundle/bundle.h"
#include "workshop/starter/starter.h"
#include "workshop/hub/hub.h"
#include "stock/memory/bytes/bytes.h"
#include "world/scenes/scenes.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/machine/machine.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::project_reads_and_resolves_paths ( check& report ) {

	workshop::project made;
	workshop::project back;
	stock::lines_writer out;
	stock::text why;

	made.name = stock::text ( "Ember" );
	made.scene = stock::text ( "levels/first.scene" );
	made.module = stock::text ( "../module" );
	made.actions = stock::text ( "keys.actions" );
	made.width = 1920;
	made.height = 1080;
	workshop::project_write ( made, out );

	bool read = workshop::project_read ( out.out.get ( ), out.out.size ( ), back, why );

	report.expect ( read && back.name == "Ember" && back.scene == "levels/first.scene" && back.module == "../module" && back.actions == "keys.actions" && back.width == 1920 && back.height == 1080, why.empty ( ) ? "a project reads back as it was written" : why.get ( ) );

	back.folder = stock::text ( "C:/games/ember/project" );
	report.expect ( workshop::project_path ( back, back.scene ) == "C:/games/ember/project/levels/first.scene", "paths are taken from the project's own folder" );
	report.expect ( workshop::project_path ( back, stock::text ( "D:/shared/sounds" ) ) == "D:/shared/sounds" && workshop::project_path ( back, stock::text ( ) ).empty ( ), "an absolute path stays as it is, and an empty one stays empty" );

	stock::text sample;

	report.expect ( code::build_sdk_folder ( sample ) && workshop::project_open ( stock::path_join ( stock::path_parent ( stock::path_parent ( sample ) ), "samples/ember/project/ember.project" ), back, why ) && back.name == "Ember" && os::file_is_folder ( workshop::project_path ( back, back.module ) ) && os::file_exists ( workshop::project_path ( back, back.actions ) ), why.empty ( ) ? "Ember's project opens and names its module folder and action file" : why.get ( ) );

}

void tests::project_refuses_mistakes ( check& report ) {

	workshop::project back;
	stock::text why;
	const char* game = "lathe game 1\nscene \"a.scene\"\nmodule \"game.dll\"\n";
	const char* nameless = "lathe project 1\nscene \"a.scene\"\nmodule \"m\"\n";
	const char* foldered = "lathe project 1\nname \"a/b\"\nscene \"a.scene\"\nmodule \"m\"\n";
	const char* wide = "lathe project 1\nname \"A\"\nscene \"a.scene\"\nmodule \"m\"\nwindow 99999 10\n";

	report.expect ( !workshop::project_read ( game, stock::length ( game ), back, why ) && why == "line 1: not a Lathe project", "a shipped game is not a project" );
	report.expect ( !workshop::project_read ( nameless, stock::length ( nameless ), back, why ) && why == "a project names its game, its scene and its module", "a project without a name is refused" );
	report.expect ( !workshop::project_read ( foldered, stock::length ( foldered ), back, why ) && why.starts ( "line 2:" ), "a name that would make a folder is refused" );
	report.expect ( !workshop::project_read ( wide, stock::length ( wide ), back, why ) && why.starts ( "line 5:" ), "a window out of range is refused" );
	report.expect ( !workshop::project_open ( stock::text ( "no such folder/none.project" ), back, why ) && why.starts ( "cannot read the project" ), "a missing project file is named" );

}

void tests::project_ships_from_the_editor ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "project_ships_from_the_editor", tools, sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );
	workshop::project opened;
	stock::text why;

	os::folder_create ( module );
	build_write ( module, "game.h", driver_header ( ) );
	build_write ( module, "game.cpp", driver_code ( false ) );
	build_write ( root, "bench.project", "lathe project 1\nname \"Bench\"\nscene \"bench.scene\"\nmodule \"module\"\nwindow 640 360\n" );

	if ( !report.expect ( workshop::project_open ( stock::path_join ( root, "bench.project" ), opened, why ), why.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	uint64_t one = 0;
	stock::text shipped;

	{

		journal_bench bench;
		workshop::action_registry registry;
		workshop::action_context at;
		workshop::shell made;
		stock::list < uint8_t > bytes;
		fonts::face font;

		journal_bench_start ( bench );
		workshop::actions_builtin ( registry );
		at.doc = &bench.doc;
		fonts::pixel_font_open ( bytes, font );
		one = workshop::journal_create ( bench.doc );
		workshop::journal_set ( bench.doc, one, "position.value", "3 0 0" );

		workshop::action_result refused = workshop::actions_command ( registry, at, "game_ship" );

		report.expect ( !refused.fine && refused.message == "this needs an open project; start the editor with --project", "shipping without a project says what is missing" );

		workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
		shell_frame_at ( made, nullptr, false );
		report.expect ( shell_node ( made, gui::node_kind::BUTTON, "Ship" ) == nullptr, "and the editor offers no Ship button then" );

		at.game = &opened;
		shell_frame_at ( made, nullptr, false );
		shell_click ( made, gui::node_kind::BUTTON, "Ship" );
		report.expect ( made.status.starts ( "shipped Bench to " ), made.status.get ( ) );
		shipped = stock::path_join ( stock::path_join ( stock::path_parent ( stock::path_parent ( sdk ) ), "build/ship/Bench" ), "Bench.game" );
		shell_frame_at ( made, nullptr, false );

		int64_t counted = 0;

		for ( int64_t size : made.shipped.sizes )
			counted += size;

		stock::writer seen;

		seen.add ( made.shipped.folder ).letter ( ' ' ).number ( made.shipped.files.count ( ) ).letter ( ' ' ).add ( stock::path_parent ( shipped ) );
		report.expect ( made.shipped.made && made.shipped.fine && made.shipped.folder == stock::path_parent ( shipped ) && made.shipped.files.count ( ) == 4 && made.shipped.total == counted && made.shipped.total > 0 && made.shipped.seconds > 0.0 && made.shipped.hash != 0, seen.get ( ) );
		report.expect ( workshop::dock_is_shown ( made.layout, static_cast < int32_t > ( workshop::dock_view::SHIP ) ) && shell_node ( made, gui::node_kind::TEXT, stock::writer ( ).add ( "Bench" ).add ( os::program_suffix ( ) ).take ( ).get ( ) ) && shell_node ( made, gui::node_kind::TEXT, "Shipped" ) && shell_node ( made, gui::node_kind::TEXT, "Total" ), "the Ship button shows the Ship view with the report" );

		made.ship_folder = stock::path_join ( root, "view" );
		shell_frame_at ( made, nullptr, false );

		gui::node own;

		for ( const gui::node& one : made.ui.nodes )
			if ( one.kind == gui::node_kind::BUTTON && one.words == "Ship" )
				own = one;

		shell_frame_at ( made, &own, false );
		shell_frame_at ( made, &own, true );
		shell_frame_at ( made, &own, false );
		report.expect ( made.shipped.fine && made.shipped.folder == made.ship_folder && os::file_exists ( stock::path_join ( made.ship_folder, "Bench.game" ) ), "the view's own Ship ships to the folder written in it" );

		workshop::action_result to_folder = workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "game_ship out=\"" ).add ( stock::path_join ( root, "out" ) ).add ( "\"" ).get ( ) ).get ( ) );

		report.expect ( to_folder.fine && to_folder.value == stock::path_join ( stock::path_join ( root, "out" ), "Bench.game" ) && bench.doc.at == 2, "an out folder can be given, and shipping is not a step of the scene" );

	}

	{

		ship::player_state played;
		stock::text problem;
		bool started = ship::player_open ( played, stock::path_join ( stock::path_join ( root, "out" ), "Bench.game" ), problem ) && ship::player_ticks ( played, 1, nullptr );

		report.expect ( started && played.game.width == 640 && world::scenes_find ( *played.play.in, one ).valid ( ), problem.empty ( ) ? "the shipped game holds the scene as the editor had it, with the project's window" : problem.get ( ) );

	}

	stock::text objects = stock::path_join ( stock::path_parent ( stock::path_parent ( sdk ) ), "build/modules/Bench-ship" );

	if ( os::file_exists ( shipped ) )
		os::folder_remove_tree ( stock::path_parent ( shipped ) );

	if ( os::file_is_folder ( objects ) )
		os::folder_remove_tree ( objects );

	os::folder_remove_tree ( root );

}

void tests::project_starter_ships_and_plays ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	stock::text root;
	stock::text path;
	stock::text why;

	if ( !driver_prepare ( "project_starter_ships_and_plays", tools, asked.sdk, root ) )
		return;

	report.expect ( !workshop::starter_make ( root, stock::text ( "a/b" ), path, why ) && why == "a project's name must be a plain file name", "a name with a folder in it is refused" );

	stock::text folder = stock::path_join ( root, "made here" );

	if ( !report.expect ( workshop::starter_make ( folder, stock::text ( "Kite" ), path, why ), why.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	report.expect ( !workshop::starter_make ( folder, stock::text ( "Kite" ), path, why ) && why.find ( "is already there" ) >= 0, "a project is never made over one that is there" );

	workshop::project game;

	report.expect ( workshop::project_open ( path, game, why ) && game.name == "Kite" && os::file_exists ( workshop::project_path ( game, game.actions ) ), why.empty ( ) ? "the starter is a project with its scene, code and action file" : why.get ( ) );

	os::program_path ( asked.program );
	asked.name = game.name;
	asked.scene = workshop::project_path ( game, game.scene );
	asked.module = workshop::project_path ( game, game.module );
	asked.actions = workshop::project_path ( game, game.actions );
	asked.out = stock::path_join ( root, "Kite" );
	asked.build = stock::path_join ( root, "objects" );

	ship::ship_result made;

	if ( !report.expect ( ship::ship_make ( asked, tools, made ), made.problem.get ( ) ) ) {

		stock::writer said;

		code::problems_write ( made.report, said );
		report.expect ( false, said.get ( ) );
		os::folder_remove_tree ( root );

		return;

	}

	{

		ship::player_state played;

		if ( report.expect ( ship::player_open ( played, made.game, why ), why.get ( ) ) ) {

			play::play_hold_action ( played.play, "move", 60, 1.0f, 0.0f, why );
			ship::player_ticks ( played, 61, nullptr );

			world::entity hero = world::scenes_find ( *played.play.in, 3 );
			double x = -1.0;

			if ( hero.valid ( ) )
				stock::bytes_copy ( &x, world::world_read ( *played.play.in, hero, played.play.in->types.position ), 8 );

			report.expect ( x > 4.999 && x < 5.001, "the starter builds, ships, and its player moves five units a second" );

		}

	}

	os::folder_remove_tree ( root );

}

void tests::project_hub_finds_and_remembers ( check& report ) {

	stock::text root;
	stock::text path;
	stock::text why;

	if ( os::folder_temp_make ( "lathe-hub", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	stock::text samples = stock::path_join ( root, "samples/one/project" );
	stock::text recent = stock::path_join ( root, "settings/recent.lines" );

	os::folder_create ( stock::path_join ( root, "samples" ) );
	os::folder_create ( stock::path_join ( root, "samples/one" ) );
	os::folder_create ( samples );
	build_write ( samples, "one.project", "lathe project 1\nname \"One\"\nscene \"one.scene\"\nmodule \"../module\"\n" );
	workshop::starter_make ( stock::path_join ( root, "mine" ), stock::text ( "Mine" ), path, why );

	stock::list < workshop::hub_entry > found;

	workshop::hub_find ( root, recent, found );
	report.expect ( found.count ( ) == 1 && found [ 0 ].name == "One" && found [ 0 ].sample, "the start page finds the sample projects" );
	report.expect ( found.count ( ) == 1 && found [ 0 ].place == "samples/one", "a sample is shown by its folder under the samples" );

	report.expect ( workshop::hub_remember ( recent, path ), "opening a project remembers it" );
	workshop::hub_find ( root, recent, found );
	report.expect ( found.count ( ) == 2 && found [ 0 ].name == "Mine" && !found [ 0 ].sample && found [ 1 ].name == "One", "and lists it first after that" );
	report.expect ( found.count ( ) == 2 && found [ 0 ].place == stock::path_parent ( stock::path_parent ( path ) ), "shown by the folder that holds the game" );

	workshop::hub_remember ( recent, stock::path_join ( samples, "one.project" ) );
	workshop::hub_remember ( recent, path );

	stock::list < stock::text > remembered;

	workshop::hub_read_recent ( recent, remembered );
	report.expect ( remembered.count ( ) == 2 && remembered [ 0 ] == path, "each project once, the newest first" );

	for ( int32_t i = 0; i < 12; i++ )
		workshop::hub_remember ( recent, stock::text ( stock::writer ( ).add ( "gone " ).number ( i ).get ( ) ) );

	workshop::hub_read_recent ( recent, remembered );
	report.expect ( remembered.count ( ) == HUB_RECENT_MOST, "it keeps the ten newest" );

	workshop::hub_find ( root, recent, found );
	report.expect ( found.count ( ) == 1 && found [ 0 ].name == "One", "projects that are gone are left out" );
	os::folder_remove_tree ( root );

}

void tests::project_tests ( suite& into ) {

	into.add ( "project_reads_and_resolves_paths", project_reads_and_resolves_paths );
	into.add ( "project_refuses_mistakes", project_refuses_mistakes );
	into.add ( "project_ships_from_the_editor", project_ships_from_the_editor );
	into.add ( "project_starter_ships_and_plays", project_starter_ships_and_plays );
	into.add ( "project_hub_finds_and_remembers", project_hub_finds_and_remembers );

}