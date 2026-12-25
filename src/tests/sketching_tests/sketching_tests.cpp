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

bool tests::sketching_play ( check& report, const workshop::project& game, const stock::text& root, ship::ship_request& asked, const code::toolset& tools, const char* extra, ship::player_state& played ) {

	ship::ship_result made;
	stock::list < uint8_t > scene;
	stock::text why;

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

	if ( !report.expect ( shipped, said.get ( ) ) )
		return false;

	report.same ( made.report.items.count ( ), 0, "all of it builds without a warning" );

	return report.expect ( ship::player_open ( played, made.game, why ), why.get ( ) );

}

void tests::sketching_code_builds_and_runs ( check& report ) {

	const char* names [ SKETCHING_COUNT ] = { "health", "lift", "drift", "score", "landed", "squad", "duel" };
	const char* extra = "@50 entity\n@50 position.value 0.0 0.0 0.0\n@50 game::lift.speed 2.0\n@50 game::health.amount 3.0\n@51 entity\n@51 position.value 0.0 0.0 0.0\n@51 squad::member.speed 3.0\n";
	code::toolset tools;
	ship::ship_request asked;
	ship::player_state played;
	workshop::project game;
	stock::list < stock::text > files;
	stock::text root;
	stock::text path;
	stock::text why;

	if ( !driver_prepare ( "sketching_code_builds_and_runs", tools, asked.sdk, root ) )
		return;

	report.expect ( workshop::starter_make ( root, stock::text ( "Sketched" ), path, why ) && workshop::project_open ( path, game, why ), why.get ( ) );

	for ( int32_t i = 0; i < SKETCHING_COUNT; i++ )
		report.expect ( workshop::sketching_make ( game, workshop::sketching_rows [ i ], stock::text ( names [ i ] ), stock::text ( ), files, why ), why.get ( ) );

	report.same ( files.count ( ), 13, "a behavior and a system are two files, a module and a match three and the rest one" );

	if ( sketching_play ( report, game, root, asked, tools, extra, played ) ) {

		ship::player_ticks ( played, 60, nullptr );
		report.close ( project_starter_place ( played, 50, 1 ), 2.0, 0.05, "the behavior runs the entity that has it" );
		report.close ( project_starter_place ( played, 51, 1 ), 3.0, 0.05, "and so does the module" );
		report.close ( project_starter_place ( played, 50, 0 ), 0.0, 0.001, "a new system changes nothing until it is given a speed" );

	}

	os::folder_remove_tree ( root );

}

bool tests::sketching_match_open ( check& report, const char* test, const char* board, stock::text& root, ship::player_state& played ) {

	const char* entities =
		"@61 entity\n@61 duel::side.number 0\n"
		"@62 entity\n@62 duel::side.number 1\n"
		"@63 entity\n@63 position.value 0.0 0.0 0.0\n@63 duel::contender.side 0\n"
		"@64 entity\n@64 position.value 0.0 0.0 0.0\n@64 duel::contender.side 1\n"
		"@65 entity\n@65 position.value 10.0 0.0 0.0\n@65 duel::start_place.side 0\n"
		"@66 entity\n@66 position.value -10.0 0.0 0.0\n@66 duel::start_place.side 1\n"
		"@67 entity\n@67 position.value 0.0 0.0 0.0\n@67 game::probe.side 0\n";
	const char* header =
		"#pragma once\n"
		"#include \"duel/parts/parts.h\"\n"
		"namespace game {\n"
		"struct [[lathe::component]] probe { int32_t side = 0; };\n"
		"[[lathe::system ( tick )]] void probe_hit ( lathe::query < lathe::entity, const duel::contender&, lathe::position& > players, lathe::emit < duel::knocked_out > tell, const lathe::tick& now );\n"
		"[[lathe::system ( tick, after ( probe_hit ) )]] void probe_read ( lathe::query < lathe::position&, const probe& > probes, lathe::query < const duel::board& > boards, lathe::query < const duel::side& > sides );\n"
		"}\n";
	const char* rules =
		"#include \"probe/probe.h\"\n"
		"void game::probe_hit ( lathe::query < lathe::entity, const duel::contender&, lathe::position& > players, lathe::emit < duel::knocked_out > tell, const lathe::tick& now ) {\n"
		"duel::knocked_out told;\n"
		"if ( now.number != 30 && now.number != 100 ) return;\n"
		"for ( auto [ who, player, position ] : players ) { if ( player.side == 0 ) told.by = who; else { told.who = who; position.value.y = 5.0; } }\n"
		"tell ( told );\n"
		"}\n"
		"void game::probe_read ( lathe::query < lathe::position&, const probe& > probes, lathe::query < const duel::board& > boards, lathe::query < const duel::side& > sides ) {\n"
		"for ( auto [ position, own ] : probes ) {\n"
		"for ( auto [ match ] : boards ) { position.value.x = match.round; position.value.z = match.phase; }\n"
		"for ( auto [ team ] : sides ) if ( team.number == own.side ) position.value.y = team.wins;\n"
		"}\n"
		"}\n";
	code::toolset tools;
	ship::ship_request asked;
	workshop::project game;
	stock::list < stock::text > files;
	stock::text path;
	stock::text why;

	if ( !driver_prepare ( test, tools, asked.sdk, root ) )
		return false;

	report.expect ( workshop::starter_make ( root, stock::text ( "Duel" ), path, why ) && workshop::project_open ( path, game, why ), why.get ( ) );
	report.expect ( workshop::sketching_make ( game, *workshop::sketching_find ( stock::text ( "match" ) ), stock::text ( "duel" ), stock::text ( ), files, why ), why.get ( ) );

	stock::text probe = stock::path_join ( workshop::project_path ( game, game.module ), "probe" );

	os::folder_create ( probe );
	build_write ( probe, "probe.h", header );
	build_write ( probe, "probe.cpp", rules );

	stock::text extra = stock::writer ( ).add ( board ).add ( entities ).take ( );

	if ( sketching_play ( report, game, root, asked, tools, extra.get ( ), played ) )
		return true;

	os::folder_remove_tree ( root );

	return false;

}

void tests::sketching_match_brings_players_back ( check& report ) {

	const char* board = "@60 entity\n@60 duel::board.round_time 1.0\n@60 duel::board.between_time 0.5\n@60 duel::board.back_time 0.25\n@60 duel::board.time_left 0.25\n";
	ship::player_state played;
	stock::text root;

	if ( !sketching_match_open ( report, "sketching_match_brings_players_back", board, root, played ) )
		return;

	ship::player_ticks ( played, 40, nullptr );
	report.close ( project_starter_place ( played, 64, 1 ), 5.0, 0.001, "a fallen player waits" );
	report.close ( project_starter_place ( played, 67, 2 ), 1.0, 0.001, "and the round goes on" );
	ship::player_ticks ( played, 15, nullptr );
	report.close ( project_starter_place ( played, 64, 1 ), 0.0, 0.001, "then is back at a start place" );
	ship::player_ticks ( played, 30, nullptr );
	report.close ( project_starter_place ( played, 67, 2 ), 2.0, 0.001, "the round ends when its time is up" );
	report.close ( project_starter_place ( played, 67, 1 ), 1.0, 0.001, "and the side with the most points wins it" );
	os::folder_remove_tree ( root );

}

void tests::sketching_match_plays_its_rounds ( check& report ) {

	const char* board = "@60 entity\n@60 duel::board.round_time 5.0\n@60 duel::board.between_time 0.5\n@60 duel::board.rounds_to_win 2\n@60 duel::board.time_left 0.25\n";
	ship::player_state played;
	stock::text root;

	if ( sketching_match_open ( report, "sketching_match_plays_its_rounds", board, root, played ) ) {

		ship::player_ticks ( played, 25, nullptr );
		report.close ( project_starter_place ( played, 67, 0 ), 1.0, 0.001, "the first round begins after the warmup" );
		report.close ( project_starter_place ( played, 63, 0 ), 10.0, 0.001, "the first side starts at its place" );
		report.close ( project_starter_place ( played, 64, 0 ), -10.0, 0.001, "and the second at its own" );
		ship::player_ticks ( played, 15, nullptr );
		report.close ( project_starter_place ( played, 67, 1 ), 1.0, 0.001, "the side left standing wins the round" );
		report.close ( project_starter_place ( played, 67, 2 ), 2.0, 0.001, "and there is a wait before the next" );
		report.close ( project_starter_place ( played, 64, 1 ), 5.0, 0.001, "the fallen stay where they fell" );
		ship::player_ticks ( played, 40, nullptr );
		report.close ( project_starter_place ( played, 67, 0 ), 2.0, 0.001, "the second round begins" );
		report.close ( project_starter_place ( played, 64, 1 ), 0.0, 0.001, "with everyone back at a start place" );
		ship::player_ticks ( played, 40, nullptr );
		report.close ( project_starter_place ( played, 67, 1 ), 2.0, 0.001, "a second win" );
		report.close ( project_starter_place ( played, 67, 2 ), 3.0, 0.001, "ends the match" );
		os::folder_remove_tree ( root );

	}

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
	into.add ( "sketching_match_plays_its_rounds", sketching_match_plays_its_rounds );
	into.add ( "sketching_match_brings_players_back", sketching_match_brings_players_back );
	into.add ( "sketching_refuses_bad_names_and_places", sketching_refuses_bad_names_and_places );
	into.add ( "sketching_content_view_makes_code", sketching_content_view_makes_code );

}