#include "tests/live_tests/live_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/build_tests/build_tests.h"
#include "code/live/checks/checks.h"
#include "code/loader/load/load.h"
#include "play/session/session.h"
#include "world/cells/cells.h"
#include "world/resources/resources.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "code/live/watch/watch.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::live_count_ticks ( world::system_context& context ) {

	( *static_cast < int32_t* > ( context.record->given ) )++;

}

bool tests::live_begin ( const char* test, live_bench& bench, world::world& game, world::schedule& plan, code::live_session& live, check& report ) {

	if ( !driver_prepare ( test, bench.tools, bench.sdk, bench.root ) )
		return false;

	world::system_record counting;
	code::build_result made;

	live_write ( bench, "game/game.h", driver_header ( ) );
	live_write ( bench, "game/game.cpp", driver_code ( false ) );
	bench.asked.name = stock::text ( "game" );
	bench.asked.sources.push ( stock::path_join ( bench.root, "game/game.h" ) );
	bench.asked.sources.push ( stock::path_join ( bench.root, "game/game.cpp" ) );
	bench.asked.folder = stock::path_join ( bench.root, "out" );
	bench.asked.sdk = bench.sdk;
	bench.asked.debug_info = false;
	world::world_start ( game );
	counting.name = stock::text ( "count_ticks" );
	counting.run = live_count_ticks;
	counting.given = &bench.ticks;
	world::schedule_add ( plan, counting );
	code::live_start ( live, game, plan );

	if ( !report.expect ( code::live_add ( live, bench.tools, bench.asked, made ) == 0, live.problem.empty ( ) ? "the module builds and loads" : live.problem.get ( ) ) ) {

		code::live_stop ( live );
		os::folder_remove_tree ( bench.root );

		return false;

	}

	int32_t mover = world::types_find ( game.types, "game::mover" );
	int32_t position = world::types_find ( game.types, "position" );
	const int32_t both [ 2 ] = { position, mover };
	lathe::tick step;

	for ( int32_t i = 0; i < 10; i++ ) {

		bench.made [ i ] = world::world_create_with ( game, both, 2 );
		stock::bytes_copy ( world::world_write ( game, bench.made [ i ], mover ) + 4, &i, 4 );

	}

	step.step = 0.5;
	stock::bytes_copy ( world::resource_add ( game, world::types_find ( game.types, "tick" ) ), &step, sizeof ( lathe::tick ) );

	return true;

}

double tests::live_x ( const world::world& game, world::entity which ) {

	const uint8_t* cell = world::world_read ( game, which, world::types_find ( game.types, "position" ) );
	double x = -1.0;

	if ( cell )
		stock::bytes_copy ( &x, cell, 8 );

	return x;

}

int64_t tests::live_points ( const world::world& game ) {

	const void* total = world::resource_read ( game, world::types_find ( game.types, "game::score" ) );
	int64_t points = -1;

	if ( total )
		stock::bytes_copy ( &points, total, 8 );

	return points;

}

bool tests::live_all_x ( const world::world& game, const live_bench& bench, double wanted ) {

	for ( const world::entity& one : bench.made )
		if ( live_x ( game, one ) != wanted )
			return false;

	return true;

}

bool tests::live_write ( const live_bench& bench, const char* relative, const char* content ) {

	return build_write ( bench.root, relative, content );

}

void tests::live_swaps_code_and_keeps_state ( check& report ) {

	world::world game;
	world::schedule plan;
	code::live_session live;
	live_bench bench;

	if ( !live_begin ( "live_swaps_code_and_keeps_state", bench, game, plan, live, report ) )
		return;

	for ( int32_t t = 0; t < 2; t++ )
		world::schedule_tick ( plan, game, nullptr );

	report.expect ( live_all_x ( game, bench, 4.0 ) && live_points ( game ) == 20, "the first code runs two ticks" );

	code::build_result made;
	bool swapped = false;
	uint64_t tick = game.tick;

	live_write ( bench, "game/game.cpp", driver_code ( true ) );
	report.expect ( code::live_update ( live, bench.tools, 0, made, swapped ) && swapped && live.settling == 0, "a changed system builds and is swapped in" );
	report.expect ( world::world_count ( game ) == 10 && game.tick == tick && live_all_x ( game, bench, 4.0 ) && live_points ( game ) == 20, "every entity, the tick and the resources are kept" );

	world::schedule_tick ( plan, game, nullptr );

	stock::text where;

	report.expect ( live_all_x ( game, bench, 8.0 ), "the next tick runs the new code" );
	report.expect ( code::live_finite ( game, where ) && code::live_settle ( live, true ) && live.settling == LIVE_NONE, "the first tick passes its check and the old library is let go" );

	world::schedule_tick ( plan, game, nullptr );

	bool lanes = true;

	for ( int32_t i = 0; i < 10; i++ ) {

		const uint8_t* cell = world::world_read ( game, bench.made [ i ], world::types_find ( game.types, "position" ) );
		double y = -1.0;

		if ( cell )
			stock::bytes_copy ( &y, cell + 8, 8 );

		lanes = lanes && y == static_cast < double > ( i );

	}

	report.expect ( live_all_x ( game, bench, 12.0 ) && live_points ( game ) == 40 && lanes, "it keeps running with state carried across" );
	report.same ( bench.ticks, 4, "the engine's own systems are kept through the swap" );
	report.expect ( code::live_update ( live, bench.tools, 0, made, swapped ) && !swapped && live.swaps == 1, "with nothing changed nothing is swapped" );
	code::live_stop ( live );
	report.expect ( os::folder_remove_tree ( bench.root ) == os::file_error::NONE, "every library is let go and the test folder removed" );

}

void tests::live_converts_changed_components ( check& report ) {

	world::world game;
	world::schedule plan;
	code::live_session live;
	live_bench bench;

	if ( !live_begin ( "live_converts_changed_components", bench, game, plan, live, report ) )
		return;

	int32_t mover = world::types_find ( game.types, "game::mover" );

	for ( int32_t i = 0; i < 10; i++ ) {

		float speed = static_cast < float > ( i + 1 );

		stock::bytes_copy ( world::world_write ( game, bench.made [ i ], mover ), &speed, 4 );

	}

	world::schedule_tick ( plan, game, nullptr );
	live_write ( bench, "game/game.h", "#pragma once\n#include \"lathe.h\"\nnamespace game {\nstruct [[lathe::component]] mover { float grip = 1.5f; [[lathe::was ( speed )]] float pace = 4; int32_t lane = 0; };\nstruct [[lathe::resource]] score { int64_t points = 0; };\nstruct [[lathe::event]] bumped { int32_t by = 1; };\n}\n" );
	live_write ( bench, "game/game.cpp", "#include \"game.h\"\nnamespace game {\n[[lathe::system ( tick )]]\nvoid move ( lathe::query < lathe::position&, const mover& > things, const lathe::tick& now ) {\n\tfor ( auto [ at, how ] : things )\n\t\tat.value.x += how.pace * how.grip * now.step;\n}\n}\n" );

	code::build_result made;
	bool swapped = false;

	if ( !report.expect ( code::live_update ( live, bench.tools, 0, made, swapped ) && swapped, live.problem.empty ( ) ? "the changed component is swapped in" : live.problem.get ( ) ) ) {

		code::live_stop ( live );
		os::folder_remove_tree ( bench.root );

		return;

	}

	mover = world::types_find ( game.types, "game::mover" );

	const world::type_record* record = world::types_at ( game.types, mover );
	bool kept = record && record->size == 12;

	for ( int32_t i = 0; i < 10 && kept; i++ ) {

		const uint8_t* cell = world::world_read ( game, bench.made [ i ], mover );
		float grip = 0.0f;
		float pace = 0.0f;
		int32_t lane = -1;

		stock::bytes_copy ( &grip, cell, 4 );
		stock::bytes_copy ( &pace, cell + 4, 4 );
		stock::bytes_copy ( &lane, cell + 8, 4 );
		kept = grip == 1.5f && pace == static_cast < float > ( i + 1 ) && lane == i;

	}

	report.expect ( kept, "a new field takes its default, a renamed field keeps its value through was, the rest is moved" );
	report.expect ( world::types_find ( game.types, "game::bumped" ) >= 0 && live_points ( game ) == 10, "types the new code no longer uses stay with their data" );

	world::schedule_tick ( plan, game, nullptr );

	bool moved = true;

	for ( int32_t i = 0; i < 10; i++ )
		moved = moved && live_x ( game, bench.made [ i ] ) == ( i + 1 ) * 0.5 + ( i + 1 ) * 1.5 * 0.5;

	report.expect ( moved && code::live_settle ( live, true ), "the new code runs on the converted data" );
	code::live_stop ( live );
	os::folder_remove_tree ( bench.root );

}

void tests::live_tells_the_game_around_a_swap ( check& report ) {

	live_bench bench;

	if ( !driver_prepare ( "live_tells_the_game_around_a_swap", bench.tools, bench.sdk, bench.root ) )
		return;

	const char* header =
		"#pragma once\n"
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"struct [[lathe::component]] marker { int32_t by = 0; };\n"
		"struct [[lathe::event]] handed { int32_t by = 0; };\n"
		"struct [[lathe::resource]] notes { int32_t before = 0; int32_t after = 0; int32_t heard = 0; int32_t ticks = 0; };\n"
		"}\n";
	const char* code =
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void run ( notes& all ) {\n"
		"\tall.ticks++;\n"
		"}\n"
		"[[lathe::system ( input )]]\n"
		"void hear ( notes& all, lathe::events < handed > given ) {\n"
		"\tfor ( const handed& one : given )\n"
		"\t\tall.heard = one.by;\n"
		"}\n"
		"[[lathe::system ( before_swap )]]\n"
		"void leave ( notes& all, lathe::emit < handed > tell ) {\n"
		"\thanded one;\n"
		"\tone.by = BUILT;\n"
		"\ttell ( one );\n"
		"\tall.before = BUILT;\n"
		"}\n"
		"[[lathe::system ( after_swap )]]\n"
		"void arrive ( notes& all, lathe::commands make ) {\n"
		"\tall.after = BUILT;\n"
		"\tmake.create < marker > ( );\n"
		"}\n"
		"}\n";
	code::loaded_module loaded [ 2 ];
	stock::list < code::module_entry > modules [ 2 ];
	stock::text why;
	bool ready = true;

	for ( int32_t i = 0; i < 2 && ready; i++ ) {

		code::build_request asked;
		code::build_result made;

		live_write ( bench, "game/game.h", header );
		live_write ( bench, "game/game.cpp", stock::writer ( ).add ( "#include \"game.h\"\n#define BUILT " ).number ( i + 1 ).letter ( '\n' ).add ( code ).take ( ).get ( ) );
		asked.name = stock::text ( "game" );
		asked.sources.push ( stock::path_join ( bench.root, "game/game.h" ) );
		asked.sources.push ( stock::path_join ( bench.root, "game/game.cpp" ) );
		asked.folder = stock::path_join ( bench.root, i == 0 ? "first" : "second" );
		asked.sdk = bench.sdk;
		asked.debug_info = false;
		ready = code::build_module ( bench.tools, asked, made ) && code::load_module ( made.library, i + 1, loaded [ i ], why );
		modules [ i ].push ( loaded [ i ].entry );

	}

	world::world authored;
	play::play_state play;

	world::world_start ( authored );

	if ( report.expect ( ready && play::play_start ( play, authored, modules [ 0 ] ), why.empty ( ) ? play.problem.get ( ) : why.get ( ) ) ) {

		live_notes seen;

		play::play_tick ( play, nullptr );
		play::play_tick ( play, nullptr );
		world::cells_resource ( *play.in, world::types_find ( play.in->types, "game::notes" ), seen );
		report.expect ( seen.ticks == 2 && seen.before == 0 && seen.after == 0, "neither runs while the game only plays" );

		int32_t living = world::world_count ( *play.in );
		bool swapped = play::play_swap ( play, modules [ 1 ], why );

		world::cells_resource ( *play.in, world::types_find ( play.in->types, "game::notes" ), seen );
		report.expect ( swapped && seen.before == 1 && seen.after == 2, why.empty ( ) ? "the old code runs just before the swap and the new code just after" : why.get ( ) );
		report.expect ( seen.ticks == 2 && play.ticks == 2 && world::world_count ( *play.in ) == living + 1, "once each and outside any tick, and what the new code makes is there at once" );

		play::play_tick ( play, nullptr );
		world::cells_resource ( *play.in, world::types_find ( play.in->types, "game::notes" ), seen );
		report.expect ( seen.ticks == 3 && seen.heard == 1, "an event the old code sent reaches the new code in the first phase it runs" );
		play::play_stop ( play );

	}

	report.expect ( world::world_count ( authored ) == 0, "the scene being edited is left alone" );
	code::load_release ( loaded [ 0 ] );
	code::load_release ( loaded [ 1 ] );
	os::folder_remove_tree ( bench.root );

}

void tests::live_rolls_back_a_bad_first_tick ( check& report ) {

	world::world game;
	world::schedule plan;
	code::live_session live;
	live_bench bench;

	if ( !live_begin ( "live_rolls_back_a_bad_first_tick", bench, game, plan, live, report ) )
		return;

	for ( int32_t t = 0; t < 2; t++ )
		world::schedule_tick ( plan, game, nullptr );

	code::build_result made;
	bool swapped = false;
	uint64_t tick = game.tick;

	live_write ( bench, "game/game.cpp", "#include \"game.h\"\nnamespace game {\n[[lathe::system ( tick )]]\nvoid move ( lathe::query < lathe::position&, const mover& > things ) {\n\tfor ( auto [ at, how ] : things )\n\t\tat.value.x = at.value.x / ( how.speed - how.speed );\n}\n}\n" );
	report.expect ( code::live_update ( live, bench.tools, 0, made, swapped ) && swapped, "code with a mistake builds and is swapped in" );
	world::schedule_tick ( plan, game, nullptr );

	stock::text where;
	bool finite = code::live_finite ( game, where );

	report.expect ( !finite && where.find ( "position" ) >= 0, "its first tick leaves a number that is not finite, and the check says where" );
	report.expect ( code::live_settle ( live, finite ) && live.rollbacks == 1 && live.problem.find ( "old code" ) >= 0, "the swap is rolled back" );
	report.expect ( game.tick == tick && live_all_x ( game, bench, 4.0 ) && live_points ( game ) == 20, "the world is back as it was before the swap" );

	world::schedule_tick ( plan, game, nullptr );
	report.expect ( live_all_x ( game, bench, 6.0 ) && live_points ( game ) == 30, "and the old code runs again" );
	code::live_stop ( live );
	os::folder_remove_tree ( bench.root );

}

void tests::live_keeps_running_code_when_a_build_fails ( check& report ) {

	world::world game;
	world::schedule plan;
	code::live_session live;
	live_bench bench;

	if ( !live_begin ( "live_keeps_running_code_when_a_build_fails", bench, game, plan, live, report ) )
		return;

	code::build_result made;
	bool swapped = false;

	live_write ( bench, "game/game.cpp", "#include \"game.h\"\nnamespace game {\n[[lathe::system ( tick )]]\nvoid move ( lathe::query < lathe::position&, const mover& > things ) {\n\tnot_declared ( );\n}\n}\n" );
	report.expect ( !code::live_update ( live, bench.tools, 0, made, swapped ) && !swapped && made.report.errors > 0 && made.report.has ( "not_declared" ), "a build that fails says why" );
	world::schedule_tick ( plan, game, nullptr );
	report.expect ( live.settling == LIVE_NONE && live_all_x ( game, bench, 2.0 ) && live_points ( game ) == 10, "and the running code keeps running" );
	code::live_stop ( live );
	os::folder_remove_tree ( bench.root );

}

void tests::live_refuses_a_swap_that_cannot_schedule ( check& report ) {

	world::world game;
	world::schedule plan;
	code::live_session live;
	live_bench bench;

	if ( !live_begin ( "live_refuses_a_swap_that_cannot_schedule", bench, game, plan, live, report ) )
		return;

	world::schedule_tick ( plan, game, nullptr );

	code::build_result made;
	bool swapped = false;

	live_write ( bench, "game/game.cpp", "#include \"game.h\"\nnamespace game {\n[[lathe::system ( tick, before ( count ) )]]\nvoid move ( lathe::query < lathe::position&, const mover& > things ) { }\n[[lathe::system ( tick, before ( move ) )]]\nvoid count ( score& total ) { }\n}\n" );
	report.expect ( !code::live_update ( live, bench.tools, 0, made, swapped ) && !swapped && live.problem.find ( "not swapped" ) >= 0, "systems ordered in a circle are refused" );
	world::schedule_tick ( plan, game, nullptr );
	report.expect ( live.settling == LIVE_NONE && world::world_count ( game ) == 10 && live_all_x ( game, bench, 4.0 ) && live_points ( game ) == 20, "and the world runs on with the old code" );
	code::live_stop ( live );
	os::folder_remove_tree ( bench.root );

}

void tests::live_watch_builds_changes_in_the_background ( check& report ) {

	world::world game;
	world::schedule plan;
	code::live_session live;
	live_bench bench;

	if ( !live_begin ( "live_watch_builds_changes_in_the_background", bench, game, plan, live, report ) )
		return;

	stock::text folder = stock::path_join ( bench.root, "game" );

	live_write ( bench, "game/empty.h", "" );
	os::folder_create ( stock::path_join ( folder, "inner" ) );

	uint64_t before = code::watch_signature ( folder );

	report.expect ( before != 0 && code::watch_signature ( folder ) == before, "a folder's signature is steady while nothing changes" );

	code::live_watch watch;

	report.expect ( code::watch_start ( watch, bench.tools, bench.asked, folder ), "the watcher starts" );
	live_write ( bench, "game/game.cpp", driver_code ( true ) );
	report.expect ( code::watch_signature ( folder ) != before, "and changes when a file does, with folders and empty files beside it" );

	bool fine = false;
	stock::text library;
	code::problems problems;
	int64_t took = 0;
	bool taken = false;

	for ( int32_t i = 0; i < 300 && !taken; i++ ) {

		taken = code::watch_take ( watch, fine, library, problems, took );

		if ( !taken )
			os::clock_rest ( 50000000ll );

	}

	report.expect ( taken && fine && !library.empty ( ), "the change is built on the watcher's thread and handed over" );

	if ( taken && fine ) {

		for ( int32_t t = 0; t < 2; t++ )
			world::schedule_tick ( plan, game, nullptr );

		report.expect ( code::live_swap ( live, 0, library ), "the built library swaps in" );
		code::watch_done ( watch );
		world::schedule_tick ( plan, game, nullptr );
		report.expect ( live_all_x ( game, bench, 8.0 ) && code::live_settle ( live, true ), "and the next tick runs the changed code" );

	}

	code::watch_stop ( watch );
	code::live_stop ( live );
	os::folder_remove_tree ( bench.root );

}

bool tests::live_take ( code::live_watch& watch, bool& fine, stock::text& library ) {

	code::problems problems;
	int64_t took = 0;

	for ( int32_t i = 0; i < 300; i++ ) {

		if ( code::watch_take ( watch, fine, library, problems, took ) )
			return true;

		os::clock_rest ( 50000000ll );

	}

	return false;

}

void tests::live_watch_builds_when_asked ( check& report ) {

	world::world game;
	world::schedule plan;
	code::live_session live;
	live_bench bench;

	if ( !live_begin ( "live_watch_builds_when_asked", bench, game, plan, live, report ) )
		return;

	stock::text folder = stock::path_join ( bench.root, "game" );
	code::live_watch watch;
	bool fine = false;
	stock::text library;
	code::problems problems;
	int64_t took = 0;

	report.expect ( code::watch_start ( watch, bench.tools, bench.asked, folder ), "the watcher starts" );
	os::clock_rest ( 3 * WATCH_PAUSE );
	report.expect ( !code::watch_take ( watch, fine, library, problems, took ) && !code::watch_building ( watch ), "while no file changes, nothing is built" );

	code::watch_force ( watch, false );
	report.expect ( code::watch_building ( watch ), "asking for a build shows as building at once" );
	report.expect ( live_take ( watch, fine, library ) && fine && !library.empty ( ), "asked, it builds although no file changed, and hands the library over" );
	code::watch_done ( watch );

	code::watch_force ( watch, true );
	report.expect ( live_take ( watch, fine, library ) && fine && !library.empty ( ), "a fresh build of every file is handed over the same way" );
	code::watch_done ( watch );
	report.same ( watch.builds, 2, "two builds ran, one for each ask" );
	report.expect ( !code::watch_building ( watch ), "and nothing is building afterward" );

	code::watch_stop ( watch );
	code::live_stop ( live );
	os::folder_remove_tree ( bench.root );

}

void tests::live_watch_follows_new_and_deleted_files ( check& report ) {

	code::toolset tools;
	code::build_request asked;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "live_watch_follows_new_and_deleted_files", tools, sdk, root ) )
		return;

	stock::text folder = stock::path_join ( root, "game" );
	stock::text beside = stock::path_join ( root, "game_shared/shared.cpp" );

	os::folder_create ( stock::path_join ( folder, "doors" ) );
	build_write ( root, "game/rules.cpp", "" );
	build_write ( root, "game/lamps.cpp", "" );
	code::build_gather_folder ( folder, asked );
	asked.sources.push ( beside );

	stock::text first = asked.sources [ 1 ];

	build_write ( root, "game/doors/doors.cpp", "" );
	os::file_remove ( stock::path_join ( folder, "lamps.cpp" ) );
	code::watch_sources ( asked, folder );

	report.same ( asked.sources.count ( ), 3, "one file is added and one is gone" );
	report.expect ( asked.sources [ 0 ] == first, "a file that stays keeps its place and its path" );
	report.expect ( asked.sources [ 1 ] == beside, "a file from outside the folder is kept" );
	report.expect ( asked.sources [ 2 ].ends ( "game/doors/doors.cpp" ), "a file in a new folder is found" );
	report.same ( asked.includes.count ( ), 1, "the include folders stay as they were" );
	os::folder_remove_tree ( root );

}

void tests::live_tests ( suite& into ) {

	into.add ( "live_swaps_code_and_keeps_state", live_swaps_code_and_keeps_state );
	into.add ( "live_converts_changed_components", live_converts_changed_components );
	into.add ( "live_tells_the_game_around_a_swap", live_tells_the_game_around_a_swap );
	into.add ( "live_rolls_back_a_bad_first_tick", live_rolls_back_a_bad_first_tick );
	into.add ( "live_keeps_running_code_when_a_build_fails", live_keeps_running_code_when_a_build_fails );
	into.add ( "live_refuses_a_swap_that_cannot_schedule", live_refuses_a_swap_that_cannot_schedule );
	into.add ( "live_watch_builds_changes_in_the_background", live_watch_builds_changes_in_the_background );
	into.add ( "live_watch_builds_when_asked", live_watch_builds_when_asked );
	into.add ( "live_watch_follows_new_and_deleted_files", live_watch_follows_new_and_deleted_files );

}