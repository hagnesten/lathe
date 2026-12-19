#include "tests/compile_samples_tests/compile_samples_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "ship/bundle/bundle.h"
#include "workshop/project/project.h"
#include "workshop/browsing/browsing.h"
#include "code/build/driver/driver.h"
#include "os/files/folders/folders.h"
#include "os/process/machine/machine.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::samples_script ( ship::player_state& played, int32_t tick ) {

	stock::text why;

	switch ( tick ) {

		case 20: play::play_hold_action ( played.play, "start", 2, 0.0f, 0.0f, why ); break;
		case 40: play::play_hold_action ( played.play, "move", 120, 1.0f, 0.0f, why ); break;
		case 160: play::play_hold_action ( played.play, "jump", 1, 0.0f, 0.0f, why ); play::play_hold_action ( played.play, "dash", 1, 0.0f, 0.0f, why ); break;
		case 170: play::play_hold_action ( played.play, "move", 100, 0.0f, -1.0f, why ); break;
		case 280: play::play_hold_action ( played.play, "move", 150, -1.0f, 0.0f, why ); break;
		case 300: play::play_hold_action ( played.play, "jump", 1, 0.0f, 0.0f, why ); play::play_hold_action ( played.play, "dash", 1, 0.0f, 0.0f, why ); break;
		case 440: play::play_hold_action ( played.play, "move", 200, 0.7f, 0.7f, why ); break;
		case 500: play::play_hold_action ( played.play, "jump", 1, 0.0f, 0.0f, why ); play::play_hold_action ( played.play, "dash", 1, 0.0f, 0.0f, why ); break;
		case 650: play::play_hold_action ( played.play, "move", 200, -0.5f, -1.0f, why ); break;
		case 700: play::play_hold_action ( played.play, "jump", 1, 0.0f, 0.0f, why ); play::play_hold_action ( played.play, "dash", 1, 0.0f, 0.0f, why ); break;
		case 860: play::play_hold_action ( played.play, "move", 40, 1.0f, 0.0f, why ); break;
		default: break;

	}

}

bool tests::samples_play ( const char* sample, code::build_compiler which, const code::toolset& tools, const stock::text& root, samples_run& out ) {

	ship::ship_request asked;
	workshop::project game;
	stock::text why;
	stock::writer project;
	stock::writer folder;

	out = samples_run ( );

	if ( !code::build_sdk_folder ( asked.sdk ) ) {

		out.problem = stock::text ( "the SDK is not beside this program" );

		return false;

	}

	stock::text samples;

	project.add ( sample ).add ( "/project/" ).add ( sample ).add ( ".project" );
	driver_samples ( samples );

	if ( !workshop::project_open ( stock::path_join ( samples, project.take ( ) ), game, why ) ) {

		out.problem = why;

		return false;

	}

	folder.add ( sample ).letter ( '-' ).add ( code::build_compiler_name ( which ) );
	os::program_path ( asked.program );
	asked.name = game.name;
	asked.scene = workshop::project_path ( game, game.scene );
	asked.module = workshop::project_path ( game, game.module );
	asked.actions = workshop::project_path ( game, game.actions );
	asked.width = game.width;
	asked.height = game.height;
	asked.compiler = which;
	asked.content = workshop::browsing_root ( game );
	asked.out = stock::path_join ( root, folder.get ( ) );
	asked.build = stock::path_join ( root, folder.add ( "-objects" ).get ( ) );

	ship::ship_result made;

	if ( !ship::ship_make ( asked, tools, made ) ) {

		stock::writer said;

		said.add ( code::build_compiler_name ( which ) ).add ( " did not ship " ).add ( sample ).add ( ": " ).add ( made.problem ).letter ( ' ' );
		code::problems_write ( made.report, said );
		out.problem = said.take ( );

		return false;

	}

	ship::player_state played;

	if ( !ship::player_open ( played, made.game, why ) ) {

		out.problem = why;

		return false;

	}

	uint64_t last = 0;

	for ( int32_t tick = 0; tick < COMPILE_SAMPLES_TICKS; tick++ ) {

		samples_script ( played, tick );

		if ( !ship::player_ticks ( played, 1, nullptr ) ) {

			out.problem = stock::writer ( ).add ( "tick " ).number ( tick ).add ( " failed" ).take ( );

			return false;

		}

		uint64_t hash = ship::player_hash ( played );

		out.changes += tick > 0 && hash != last ? 1 : 0;
		out.hashes.push ( hash );
		last = hash;

	}

	out.fine = true;

	return true;

}

void tests::samples_compare ( const char* sample, check& report ) {

	code::toolset tools;
	stock::text root;
	stock::writer test;

	test.add ( "lathe_built_" ).add ( sample ).add ( "_ticks_like_clang" );

	if ( os::system_now ( ) != os::system_kind::WINDOWS ) {

		report.skip ( "Lathe's compiler writes Windows modules only" );

		return;

	}

	if ( !code::tools_find ( code::tool_places_here ( nullptr ), tools ) ) {

		build_tools_skipped ( test.get ( ) );

		return;

	}

	stock::text samples;

	if ( !driver_samples ( samples ) ) {

		report.skip ( "the sample games are not beside this checkout" );

		return;

	}

	if ( !report.expect ( os::folder_temp_make ( "lathe-samples", root ) == os::file_error::NONE, "a temporary folder" ) )
		return;

	samples_run clang;
	samples_run lathe;
	bool clang_played = samples_play ( sample, code::build_compiler::CLANG, tools, root, clang );

	report.expect ( clang_played, clang.problem.empty ( ) ? "the clang build did not play, without saying why" : clang.problem.get ( ) );

	bool lathe_played = clang_played && samples_play ( sample, code::build_compiler::LATHE, tools, root, lathe );

	if ( clang_played )
		report.expect ( lathe_played, lathe.problem.empty ( ) ? "the build by Lathe's compiler did not play, without saying why" : lathe.problem.get ( ) );

	if ( clang_played && lathe_played ) {

		int32_t first = -1;

		for ( int32_t i = 0; i < clang.hashes.count ( ) && first < 0; i++ )
			if ( i >= lathe.hashes.count ( ) || clang.hashes [ i ] != lathe.hashes [ i ] )
				first = i;

		stock::writer said;

		if ( first < 0 )
			said.add ( "all " ).number ( clang.hashes.count ( ) ).add ( " ticks give the same world hash from both builds, last " ).hex ( clang.hashes.back ( ), 16 );
		else
			said.add ( "the worlds part at tick " ).number ( first ).add ( ": clang " ).hex ( clang.hashes [ first ], 16 ).add ( ", lathe " ).hex ( first < lathe.hashes.count ( ) ? lathe.hashes [ first ] : 0, 16 );

		report.expect ( first < 0 && lathe.hashes.count ( ) == clang.hashes.count ( ), said.get ( ) );
		report.expect ( clang.changes > COMPILE_SAMPLES_TICKS / 10, stock::writer ( ).add ( "and the game moves: the world changed on " ).number ( clang.changes ).add ( " ticks" ).get ( ) );

	}

	os::folder_remove_tree ( root );

}

void tests::lathe_built_glean_ticks_like_clang ( check& report ) {

	samples_compare ( "glean", report );

}

void tests::lathe_built_ember_ticks_like_clang ( check& report ) {

	samples_compare ( "ember", report );

}

void tests::lathe_built_ledge_ticks_like_clang ( check& report ) {

	samples_compare ( "ledge", report );

}

void tests::projects_record_the_compiler_choice ( check& report ) {

	workshop::project made;
	workshop::project back;
	stock::lines_writer out;
	stock::text why;

	made.name = stock::text ( "Game" );
	made.scene = stock::text ( "first.scene" );
	made.module = stock::text ( "../module" );
	made.compiler = code::build_compiler::LATHE;
	workshop::project_write ( made, out );

	bool read = workshop::project_read ( out.out.get ( ), out.out.size ( ), back, why );

	report.expect ( read && back.compiler == code::build_compiler::LATHE, why.empty ( ) ? "a project that builds with Lathe's compiler says so and reads back" : why.get ( ) );
	report.expect ( stock::text ( out.out.get ( ), out.out.size ( ) ).find ( "compiler lathe" ) >= 0, "as the line compiler lathe" );

	const char* plain = "lathe project 1\nname \"Game\"\nscene \"a.scene\"\nmodule \"m\"\n";
	const char* clang = "lathe project 1\nname \"Game\"\nscene \"a.scene\"\nmodule \"m\"\ncompiler clang\n";
	const char* other = "lathe project 1\nname \"Game\"\nscene \"a.scene\"\nmodule \"m\"\ncompiler gcc\n";

	report.expect ( workshop::project_read ( plain, stock::length ( plain ), back, why ) && back.compiler == code::build_compiler::CLANG, "a project without the line builds with clang" );
	report.expect ( workshop::project_read ( clang, stock::length ( clang ), back, why ) && back.compiler == code::build_compiler::CLANG, "compiler clang reads" );
	report.expect ( !workshop::project_read ( other, stock::length ( other ), back, why ) && why.find ( "line 5" ) >= 0, "a compiler Lathe does not drive is refused with its line" );

}

void tests::compile_samples_tests ( suite& into ) {

	into.add ( "projects_record_the_compiler_choice", projects_record_the_compiler_choice );
	into.add ( "lathe_built_glean_ticks_like_clang", lathe_built_glean_ticks_like_clang );
	into.add ( "lathe_built_ember_ticks_like_clang", lathe_built_ember_ticks_like_clang );
	into.add ( "lathe_built_ledge_ticks_like_clang", lathe_built_ledge_ticks_like_clang );

}