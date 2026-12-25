#include "tests/sketching_tests/sketching_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/content_tests/content_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/project_tests/project_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/machine/machine.h"
#include "ship/bundle/bundle.h"
#include "ship/player/player.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/project/project.h"
#include "workshop/sketching/sketching.h"
#include "workshop/starter/starter.h"
#include "workshop/views/filing/filing.h"

void tests::sketching_code_builds_and_runs ( check& report ) {

	const char* names [ SKETCHING_COUNT ] = { "health", "lift", "drift", "score", "landed", "squad" };
	const char* extra = "@50 entity\n@50 position.value 0.0 0.0 0.0\n@50 game::lift.speed 2.0\n@50 game::health.amount 3.0\n@51 entity\n@51 position.value 0.0 0.0 0.0\n@51 squad::member.speed 3.0\n";
	code::toolset tools;
	ship::ship_request asked;
	ship::ship_result made;
	workshop::project game;
	stock::list < stock::text > files;
	stock::list < uint8_t > scene;
	stock::text root;
	stock::text path;
	stock::text why;

	if ( !driver_prepare ( "sketching_code_builds_and_runs", tools, asked.sdk, root ) )
		return;

	report.expect ( workshop::starter_make ( root, stock::text ( "Sketched" ), path, why ) && workshop::project_open ( path, game, why ), why.get ( ) );

	for ( int32_t i = 0; i < SKETCHING_COUNT; i++ )
		report.expect ( workshop::sketching_make ( game, workshop::sketching_rows [ i ], stock::text ( names [ i ] ), stock::text ( ), files, why ), why.get ( ) );

	report.same ( files.count ( ), 10, "a behavior and a system are two files, a module three and the rest one" );

	os::program_path ( asked.program );
	asked.name = game.name;
	asked.scene = workshop::project_path ( game, game.scene );
	asked.module = workshop::project_path ( game, game.module );
	asked.actions = workshop::project_path ( game, game.actions );
	asked.out = stock::path_join ( root, "shipped" );
	asked.build = stock::path_join ( root, "objects" );
	os::file_load ( asked.scene, scene );

	stock::text whole = stock::writer ( ).add ( reinterpret_cast < const char* > ( scene.data ( ) ), scene.count ( ) ).add ( extra ).take ( );

	os::file_save ( asked.scene, whole.get ( ), whole.size ( ) );

	bool shipped = ship::ship_make ( asked, tools, made );
	stock::writer said;

	said.add ( made.problem ).letter ( '\n' );
	code::problems_write ( made.report, said );

	if ( report.expect ( shipped, said.get ( ) ) ) {

		ship::player_state played;

		report.same ( made.report.items.count ( ), 0, "all of it builds without a warning" );

		if ( report.expect ( ship::player_open ( played, made.game, why ), why.get ( ) ) ) {

			ship::player_ticks ( played, 60, nullptr );
			report.close ( project_starter_place ( played, 50, 1 ), 2.0, 0.05, "the behavior runs the entity that has it" );
			report.close ( project_starter_place ( played, 51, 1 ), 3.0, 0.05, "and so does the module" );
			report.close ( project_starter_place ( played, 50, 0 ), 0.0, 0.001, "a new system changes nothing until it is given a speed" );

		}

	}

	os::folder_remove_tree ( root );

}

void tests::sketching_refuses_bad_names_and_places ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	stock::text module = stock::path_join ( root, "Bench/module" );

	workshop::actions_builtin ( registry );
	at.game = &opened;

	workshop::action_result made = workshop::actions_command ( registry, at, "code_new kind=behavior name=guard folder=foes" );

	report.expect ( made.fine && made.value.ends ( "foes/guard/guard.cpp" ), made.message.get ( ) );
	report.expect ( os::file_exists ( stock::path_join ( module, "foes/guard/guard.h" ) ) && os::file_exists ( stock::path_join ( module, "foes/guard/guard.cpp" ) ), "code can go in a folder of the module" );
	report.expect ( !workshop::actions_command ( registry, at, "code_new kind=component name=guard folder=foes" ).fine, "nothing is written over" );
	report.expect ( !workshop::actions_command ( registry, at, "code_new kind=component name=lost folder=../art" ).fine && !os::file_is_folder ( stock::path_join ( root, "Bench/art/lost" ) ), "code stays in the code folder" );
	report.expect ( !workshop::actions_command ( registry, at, "code_new kind=wizard name=merlin" ).fine, "an unknown kind is refused" );

	const char* wrong [ ] = { "Guard", "2fast", "guard dog", "guard-dog", "class", "lathe", "" };

	for ( const char* name : wrong )
		report.expect ( !workshop::sketching_name_fits ( stock::text ( name ), why ), name );

	report.expect ( workshop::sketching_name_fits ( stock::text ( "guard_dog2" ), why ) && workshop::sketching_name_fits ( stock::text ( "newest" ), why ), "a name may hold a word that is taken" );
	os::folder_remove_tree ( root );

}

void tests::sketching_content_view_makes_code ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	shell_bench bench;
	workshop::shell& made = bench.made;
	stock::text module = stock::path_normalize ( stock::path_join ( root, "Bench/module" ) );

	shell_bench_start ( bench );
	bench.at.game = &opened;
	shell_bench_open ( bench );
	workshop::shell_act ( made, "view_show view=content" );
	shell_frame_at ( made, nullptr, false );
	workshop::views_filing_ask ( made, module, true );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::MENU_ITEM, "New code" );
	shell_frame_at ( made, nullptr, false );

	if ( !report.expect ( shell_node ( made, gui::node_kind::CHOICE, "Component" ) && shell_node ( made, gui::node_kind::BUTTON, "Create" ), "it asks for a kind and a name in the view" ) )
		return;

	shell_click ( made, gui::node_kind::CHOICE, "Component" );
	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::MENU_ITEM, "Behavior" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::CHOICE, "Behavior" ) != nullptr, "the kind is picked from a list" );

	workshop::views_filing_done ( made, stock::text ( "Guard" ) );
	report.expect ( made.status.find ( "small letter" ) >= 0 && !made.content.files.typed_for.empty ( ), "a name that does not fit is told, and can be typed again" );
	workshop::views_filing_done ( made, stock::text ( "guard" ) );
	report.expect ( os::file_exists ( stock::path_join ( module, "guard/guard.h" ) ) && os::file_exists ( stock::path_join ( module, "guard/guard.cpp" ) ), made.status.get ( ) );
	report.expect ( made.log.back ( ).starts ( "code_edit" ) && made.log.back ( ).find ( "guard.cpp" ) >= 0, made.log.back ( ).get ( ) );
	os::folder_remove_tree ( root );

}

void tests::sketching_tests ( suite& into ) {

	into.add ( "sketching_code_builds_and_runs", sketching_code_builds_and_runs );
	into.add ( "sketching_refuses_bad_names_and_places", sketching_refuses_bad_names_and_places );
	into.add ( "sketching_content_view_makes_code", sketching_content_view_makes_code );

}