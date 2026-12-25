#include "tests/driver_tests/driver_tests.h"
#include "play/telling/telling.h"
#include "tests/build_tests/build_tests.h"
#include "code/build/analyzing/analyzing.h"
#include "code/build/depends/depends.h"
#include "code/build/diagnostics/diagnostics.h"
#include "code/build/projects/projects.h"
#include "code/build/workspaces/workspaces.h"
#include "stock/formats/json/json.h"
#include "stock/formats/xml/xml.h"
#include "code/loader/load/load.h"
#include "code/loader/host/host.h"
#include "world/cells/cells.h"
#include "ship/bundle/bundle.h"
#include "workshop/browsing/browsing.h"
#include "workshop/project/project.h"
#include "world/resources/resources.h"
#include "world/snapshots/snapshots.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/machine/machine.h"
#include "os/process/environment/environment.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

const char* tests::driver_header ( ) {

	return
		"#pragma once\n"
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"struct [[lathe::component]] mover { float speed = 4; int32_t lane = 0; };\n"
		"struct [[lathe::resource]] score { int64_t points = 0; };\n"
		"struct [[lathe::event]] bumped { int32_t by = 1; };\n"
		"}\n";

}

const char* tests::driver_code ( bool doubled ) {

	if ( doubled )
		return
			"#include \"game.h\"\n"
			"namespace game {\n"
			"[[lathe::system ( tick )]]\n"
			"void move ( lathe::query < lathe::position&, const mover& > things, const lathe::tick& now, lathe::emit < bumped > tell ) {\n"
			"\tint32_t moved = 0;\n"
			"\tfor ( auto [ at, how ] : things ) {\n"
			"\t\tat.value.x += 2.0 * how.speed * now.step;\n"
			"\t\tat.value.y = how.lane;\n"
			"\t\tmoved++;\n"
			"\t}\n"
			"\tbumped one;\n"
			"\tone.by = moved;\n"
			"\ttell ( one );\n"
			"}\n"
			"[[lathe::system ( after_tick )]]\n"
			"void count ( lathe::events < bumped > heard, score& total ) {\n"
			"\tfor ( const bumped& one : heard )\n"
			"\t\ttotal.points += one.by;\n"
			"}\n"
			"}\n";

	return
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void move ( lathe::query < lathe::position&, const mover& > things, const lathe::tick& now, lathe::emit < bumped > tell ) {\n"
		"\tint32_t moved = 0;\n"
		"\tfor ( auto [ at, how ] : things ) {\n"
		"\t\tat.value.x += how.speed * now.step;\n"
		"\t\tat.value.y = how.lane;\n"
		"\t\tmoved++;\n"
		"\t}\n"
		"\tbumped one;\n"
		"\tone.by = moved;\n"
		"\ttell ( one );\n"
		"}\n"
		"[[lathe::system ( after_tick )]]\n"
		"void count ( lathe::events < bumped > heard, score& total ) {\n"
		"\tfor ( const bumped& one : heard )\n"
		"\t\ttotal.points += one.by;\n"
		"}\n"
		"}\n";

}

bool tests::driver_prepare ( const char* test, code::toolset& tools, stock::text& sdk, stock::text& root ) {

	if ( !code::tools_find ( code::tool_places_here ( nullptr ), tools ) ) {

		build_tools_skipped ( test );

		return false;

	}

	if ( !code::build_sdk_folder ( sdk ) ) {

		build_skipped ( test, "the SDK is not beside this program" );

		return false;

	}

	return os::folder_temp_make ( "lathe-driver", root ) == os::file_error::NONE;

}

bool tests::driver_samples ( stock::text& out ) {

	stock::text sdk;

	if ( os::environment_get ( "LATHE_SAMPLES", out ) && !out.empty ( ) && os::file_is_folder ( out ) )
		return true;

	if ( code::build_sdk_folder ( sdk ) ) {

		stock::text root = stock::path_parent ( stock::path_parent ( sdk ) );

		out = stock::path_join ( stock::path_parent ( root ), "lathe-samples" );

		if ( os::file_is_folder ( out ) )
			return true;

	}

	out = stock::text ( );

	return false;

}

bool tests::driver_sample ( const char* test, const char* relative, stock::text& out ) {

	stock::text samples;

	if ( !driver_samples ( samples ) ) {

		build_skipped ( test, "the sample games are not beside this checkout" );

		return false;

	}

	out = stock::path_join ( samples, stock::text ( relative ) );

	return true;

}

bool tests::driver_ship_sample ( const char* test, const char* sample, check& report, stock::text& root, stock::text& game ) {

	code::toolset tools;
	ship::ship_request asked;
	ship::ship_result made;
	workshop::project opened;
	stock::text file;
	stock::text why;

	if ( !driver_sample ( test, stock::writer ( ).add ( sample ).add ( "/project/" ).add ( sample ).add ( PROJECT_EXTENSION ).get ( ), file ) || !driver_prepare ( test, tools, asked.sdk, root ) )
		return false;

	bool fine = report.expect ( workshop::project_open ( file, opened, why ), why.get ( ) );

	if ( fine ) {

		os::program_path ( asked.program );
		asked.name = opened.name;
		asked.scene = workshop::project_path ( opened, opened.scene );
		asked.module = workshop::project_path ( opened, opened.module );
		asked.actions = workshop::project_path ( opened, opened.actions );
		asked.width = opened.width;
		asked.height = opened.height;
		asked.out = stock::path_join ( root, opened.name );
		asked.build = stock::path_join ( root, "objects" );
		asked.content = workshop::browsing_root ( opened );
		fine = report.expect ( ship::ship_make ( asked, tools, made ), made.problem.get ( ) );

	}

	if ( !fine )
		os::folder_remove_tree ( root );

	game = made.game;

	return fine;

}

void tests::driver_reads_dependency_files ( check& report ) {

	const char* plain = "out/game.o: game.cpp \\\n  C:\\a\\with\\ space\\game.h \\\r\n  sdk/lathe.h\n";
	stock::list < stock::text > found;

	report.expect ( code::depends_read ( plain, stock::length ( plain ), found ), "a dependency file with a target reads" );
	report.expect ( found.count ( ) == 3 && found [ 0 ] == "game.cpp" && found [ 1 ] == "C:\\a\\with space\\game.h" && found [ 2 ] == "sdk/lathe.h", "escaped spaces, backslash paths and both line ends" );

	const char* windows = "C:\\build\\game.o: C:\\src\\game.cpp C:\\src\\cost$$.h\n";

	report.expect ( code::depends_read ( windows, stock::length ( windows ), found ) && found.count ( ) == 2 && found [ 0 ] == "C:\\src\\game.cpp" && found [ 1 ] == "C:\\src\\cost$.h", "a drive letter is not the end of the target" );

	const char* two = "a.o: one.h\nb.o : two.h three.h\n";

	report.expect ( code::depends_read ( two, stock::length ( two ), found ) && found.count ( ) == 3 && found [ 2 ] == "three.h", "several rules, and a colon set apart" );
	report.expect ( !code::depends_read ( "nothing here", 12, found ) && found.empty ( ), "text with no rule is refused" );

}

void tests::driver_reads_clang_and_lld_diagnostics ( check& report ) {

	const char* output =
		"In file included from C:\\src\\game.cpp:2:\r\n"
		"C:\\a b\\game.h:12:5: error: use of undeclared identifier 'x'\r\n"
		"game.cpp:3: warning: something: odd\n"
		"C:\\src\\game.cpp:7:1: note: previous definition is here\n"
		"game.cpp:9:2: fatal error: 'missing.h' file not found\n"
		"2 errors generated.\n"
		"lld-link: error: undefined symbol: void __cdecl game::f(void)\n"
		">>> referenced by game.o\n";
	code::problems found;

	report.same ( code::diagnostics_read ( output, stock::length ( output ), found ), 6, "six diagnostics and nothing else" );

	if ( found.items.count ( ) != 6 )
		return;

	report.expect ( found.items [ 0 ].file == "C:\\a b\\game.h" && found.items [ 0 ].line == 12 && found.items [ 0 ].column == 5 && found.items [ 0 ].level == code::problem_level::ERROR && found.items [ 0 ].message == "use of undeclared identifier 'x'", "an error with a drive letter and spaces in its path" );
	report.expect ( found.items [ 1 ].line == 3 && found.items [ 1 ].column == 0 && found.items [ 1 ].level == code::problem_level::WARNING && found.items [ 1 ].message == "something: odd", "a warning with a line and no column" );
	report.expect ( found.items [ 2 ].level == code::problem_level::NOTE && found.items [ 3 ].level == code::problem_level::ERROR && found.items [ 3 ].message == "'missing.h' file not found", "notes and fatal errors" );
	report.expect ( found.items [ 4 ].file == "lld-link" && found.items [ 4 ].line == 0 && found.items [ 4 ].message.starts ( "undefined symbol" ), "a linker error" );
	report.expect ( found.items [ 5 ].level == code::problem_level::NOTE && found.items [ 5 ].message == "referenced by game.o", "and where it was referenced" );
	report.same ( found.errors, 3, "three errors counted" );

}

void tests::driver_builds_loads_and_runs_a_module ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "driver_builds_loads_and_runs_a_module", tools, sdk, root ) )
		return;

	code::loaded_module loaded;

	{

		code::build_request asked;
		code::build_result made;

		build_write ( root, "game/game.h", driver_header ( ) );
		build_write ( root, "game/game.cpp", driver_code ( false ) );
		asked.name = stock::text ( "game" );
		asked.sources.push ( stock::path_join ( root, "game/game.h" ) );
		asked.sources.push ( stock::path_join ( root, "game/game.cpp" ) );
		asked.folder = stock::path_join ( root, "out/debug" );
		asked.sdk = sdk;

		bool built = code::build_module ( tools, asked, made );

		if ( !built ) {

			stock::writer said;

			code::problems_write ( made.report, said );
			report.expect ( false, said.get ( ) );

		}

		report.expect ( built && made.compiled == 2 && made.linked && os::file_exists ( made.library ), "the module and its generated code compile and link into a library" );
		report.expect ( made.report.warnings == 0, "without warnings" );

		stock::text why;
		bool opened = built && code::load_module ( made.library, 1, loaded, why );

		if ( !built || !report.expect ( opened, why.empty ( ) ? "the library loads" : why.get ( ) ) ) {

			code::load_release ( loaded );
			os::folder_remove_tree ( root );

			return;

		}

		report.expect ( loaded.copy != made.library && os::file_exists ( loaded.copy ), "a copy is loaded so the build can write the library again" );

	}

	{

		world::world game;
		world::schedule plan;
		code::module_host host;
		stock::text why;

		world::world_start ( game );
		code::module_host_start ( host, game, plan );

		bool registered = code::module_register ( host, loaded.entry, why );

		if ( report.expect ( registered, why.empty ( ) ? "the module registers" : why.get ( ) ) ) {

			int32_t mover = world::types_find ( game.types, "game::mover" );
			int32_t score = world::types_find ( game.types, "game::score" );
			int32_t position = world::types_find ( game.types, "position" );
			int32_t tick = world::types_find ( game.types, "tick" );
			const world::type_record* record = world::types_at ( game.types, mover );

			report.expect ( record && record->size == 8 && record->fields.count ( ) == 2 && record->fields [ 1 ].offset == 4, "the module's component registers with the layout clang gave it" );
			report.expect ( plan.systems.count ( ) == 2 && world::schedule_build ( plan ), "its two systems join the schedule" );

			const int32_t both [ 2 ] = { position, mover };
			world::entity made [ 10 ] = { };

			for ( int32_t i = 0; i < 10; i++ ) {

				made [ i ] = world::world_create_with ( game, both, 2 );
				stock::bytes_copy ( world::world_write ( game, made [ i ], mover ) + 4, &i, 4 );

			}

			lathe::tick step;

			step.step = 0.5;
			stock::bytes_copy ( world::resource_add ( game, tick ), &step, sizeof ( lathe::tick ) );

			for ( int32_t t = 0; t < 3; t++ )
				world::schedule_tick ( plan, game, nullptr );

			bool moved = true;

			for ( int32_t i = 0; i < 10; i++ ) {

				lathe::position at;

				stock::bytes_copy ( &at, world::world_read ( game, made [ i ], position ), sizeof ( lathe::position ) );
				moved = moved && at.value.x == 6.0 && at.value.y == static_cast < double > ( i );

			}

			int64_t points = 0;
			const void* total = world::resource_read ( game, score );

			if ( total )
				stock::bytes_copy ( &points, total, 8 );

			report.expect ( moved, "the compiled system moves every entity" );
			report.same ( points, 30, "and its events reach the compiled system that counts them" );

		}

		code::module_host_stop ( host );

	}

	code::load_release ( loaded );
	report.expect ( os::folder_remove_tree ( root ) == os::file_error::NONE, "the library is let go and the test folder removed" );

}

void tests::driver_tells_what_components_came_and_went ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "driver_tells_what_components_came_and_went", tools, sdk, root ) )
		return;

	const char* header =
		"#pragma once\n"
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"struct [[lathe::component]] health { float now = 100; int32_t team = 0; };\n"
		"struct [[lathe::tag]] burning { };\n"
		"struct [[lathe::resource]] tally { int32_t came = 0; int32_t went = 0; float last = 0; int32_t lit = 0; int32_t out = 0; int32_t slow = 0; int32_t living = 0; };\n"
		"}\n";
	const char* code =
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void step ( lathe::query < lathe::entity, health& > all, const lathe::tick& now, lathe::commands make ) {\n"
		"\tif ( now.number == 1 )\n"
		"\t\tfor ( int32_t i = 0; i < 4; i++ )\n"
		"\t\t\tmake.create < health > ( );\n"
		"\tfor ( auto [ who, one ] : all ) {\n"
		"\t\tone.now -= 10;\n"
		"\t\tif ( now.number == 2 )\n"
		"\t\t\tmake.add ( who, burning { } );\n"
		"\t\tif ( now.number == 3 )\n"
		"\t\t\tmake.remove < burning > ( who );\n"
		"\t\tif ( now.number == 4 )\n"
		"\t\t\tmake.destroy ( who );\n"
		"\t}\n"
		"}\n"
		"[[lathe::system ( tick )]]\n"
		"void count ( lathe::gained < health > fresh, lathe::lost < health > gone, lathe::gained < burning > lit, lathe::lost < burning > out, lathe::query < const health& > all, tally& total ) {\n"
		"\ttotal.living = 0;\n"
		"\tfor ( auto [ one ] : all )\n"
		"\t\ttotal.living++;\n"
		"\tfor ( const auto& one : fresh )\n"
		"\t\ttotal.came += one.who.valid ( ) ? 1 : 0;\n"
		"\tfor ( const auto& one : gone ) {\n"
		"\t\ttotal.went++;\n"
		"\t\ttotal.last = one.was.now;\n"
		"\t}\n"
		"\tfor ( const auto& one : lit )\n"
		"\t\ttotal.lit++;\n"
		"\tfor ( const auto& one : out )\n"
		"\t\ttotal.out++;\n"
		"}\n"
		"[[lathe::system ( before_tick )]]\n"
		"void slow ( lathe::gained < health > fresh, tally& total ) {\n"
		"\tfor ( const auto& one : fresh )\n"
		"\t\ttotal.slow++;\n"
		"}\n"
		"}\n";
	code::loaded_module loaded;
	code::build_request asked;
	code::build_result made;
	stock::text why;

	build_write ( root, "game/game.h", header );
	build_write ( root, "game/game.cpp", code );
	asked.name = stock::text ( "game" );
	asked.sources.push ( stock::path_join ( root, "game/game.h" ) );
	asked.sources.push ( stock::path_join ( root, "game/game.cpp" ) );
	asked.folder = stock::path_join ( root, "out" );
	asked.sdk = sdk;

	bool built = code::build_module ( tools, asked, made );
	stock::writer said;

	code::problems_write ( made.report, said );

	if ( report.expect ( built && code::load_module ( made.library, 1, loaded, why ), built ? why.get ( ) : said.get ( ) ) ) {

		world::world game;
		world::schedule plan;
		code::module_host host;

		world::world_start ( game );
		code::module_host_start ( host, game, plan );

		if ( report.expect ( code::module_register ( host, loaded.entry, why ) && world::schedule_build ( plan ), why.get ( ) ) ) {

			int32_t health = world::types_find ( game.types, "game::health" );
			int32_t slow = world::schedule_find ( plan, "slow" );
			world::snapshot kept;
			driver_tally seen;

			plan.systems [ slow ].every = 4;
			world::world_create_with ( game, &health, 1 );
			world::world_destroy ( game, world::world_create_with ( game, &health, 1 ) );

			for ( int64_t t = 1; t <= 6; t++ ) {

				driver_step ( game, plan, t );
				world::cells_resource ( game, world::types_find ( game.types, "game::tally" ), seen );

				if ( t == 1 )
					report.expect ( seen.came == 0 && seen.went == 0 && seen.living == 1, "what was there before the first tick is not told" );

				if ( t == 2 )
					report.expect ( seen.came == 4 && seen.living == 5 && seen.lit == 0, "the entities made in one tick are told in the next, once each" );

				if ( t == 3 ) {

					report.expect ( seen.came == 4 && seen.lit == 5 && seen.out == 0, "and so is a tag that was added, while nothing is told twice" );
					world::snapshot_take ( game, kept );

				}

				if ( t == 4 )
					report.expect ( seen.out == 5 && seen.went == 0 && seen.slow == 4, "a system that runs every fourth tick is told of all that came since it last ran" );

			}

			report.expect ( seen.went == 5 && seen.last == 70.0f && seen.living == 0 && seen.came == 4 && seen.slow == 4, stock::writer ( ).add ( "a component that went is told with the values it had: " ).number ( seen.went ).add ( " went, the last with " ).real ( seen.last ).get ( ) );

			uint64_t hash = world::snapshot_hash ( game );

			world::snapshot_restore ( game, kept );

			for ( int64_t t = 4; t <= 6; t++ )
				driver_step ( game, plan, t );

			report.expect ( world::snapshot_hash ( game ) == hash, "going back and running the same ticks tells the same again" );

		}

		code::module_host_stop ( host );

	}

	code::load_release ( loaded );
	os::folder_remove_tree ( root );

}

void tests::driver_sends_events_after_a_time ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "driver_sends_events_after_a_time", tools, sdk, root ) )
		return;

	const char* header =
		"#pragma once\n"
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"struct [[lathe::component]] fuse { int32_t kind = 0; };\n"
		"struct [[lathe::event]] burnt { lathe::entity who; int32_t kind = 0; };\n"
		"struct [[lathe::resource]] tally { int32_t burnt = 0; int32_t kinds = 0; int64_t last = 0; };\n"
		"}\n";
	const char* code =
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void light ( lathe::query < lathe::entity, const fuse& > all, const lathe::tick& now, lathe::emit < burnt > tell, lathe::commands make ) {\n"
		"\tfor ( auto [ who, one ] : all ) {\n"
		"\t\tif ( now.number == 1 )\n"
		"\t\t\ttell.after ( 2.0, { who, one.kind }, who );\n"
		"\t\tif ( now.number == 2 && one.kind == 1 )\n"
		"\t\t\ttell.forget ( who );\n"
		"\t\tif ( now.number == 3 && one.kind == 2 )\n"
		"\t\t\tmake.destroy ( who );\n"
		"\t}\n"
		"}\n"
		"[[lathe::system ( tick )]]\n"
		"void count ( lathe::events < burnt > heard, const lathe::tick& now, tally& total ) {\n"
		"\tfor ( const burnt& one : heard ) {\n"
		"\t\ttotal.burnt++;\n"
		"\t\ttotal.kinds += one.kind;\n"
		"\t\ttotal.last = now.number;\n"
		"\t}\n"
		"}\n"
		"}\n";
	code::loaded_module loaded;
	code::build_request asked;
	code::build_result made;
	stock::text why;

	build_write ( root, "game/game.h", header );
	build_write ( root, "game/game.cpp", code );
	asked.name = stock::text ( "game" );
	asked.sources.push ( stock::path_join ( root, "game/game.h" ) );
	asked.sources.push ( stock::path_join ( root, "game/game.cpp" ) );
	asked.folder = stock::path_join ( root, "out" );
	asked.sdk = sdk;

	bool built = code::build_module ( tools, asked, made );
	stock::writer said;

	code::problems_write ( made.report, said );

	if ( report.expect ( built && code::load_module ( made.library, 1, loaded, why ), built ? why.get ( ) : said.get ( ) ) ) {

		world::world game;
		world::schedule plan;
		code::module_host host;

		world::world_start ( game );
		code::module_host_start ( host, game, plan );

		if ( report.expect ( code::module_register ( host, loaded.entry, why ) && world::schedule_build ( plan ), why.get ( ) ) ) {

			int32_t fuse = world::types_find ( game.types, "game::fuse" );
			int32_t tally = world::types_find ( game.types, "game::tally" );
			world::snapshot kept;
			driver_fuses seen;

			for ( int32_t kind = 1; kind <= 3; kind++ )
				stock::bytes_copy ( world::world_write ( game, world::world_create_with ( game, &fuse, 1 ), fuse ), &kind, 4 );

			for ( int64_t t = 1; t <= 4; t++ )
				driver_step ( game, plan, t );

			world::cells_resource ( game, tally, seen );
			report.same ( seen.burnt, 0, "two seconds are four ticks, and nothing comes before they are over" );
			world::snapshot_take ( game, kept );

			for ( int64_t t = 5; t <= 8; t++ )
				driver_step ( game, plan, t );

			world::cells_resource ( game, tally, seen );
			report.expect ( seen.burnt == 1 && seen.kinds == 3, "only the fuse that was neither put out nor destroyed burns down" );
			report.same ( seen.last, 5, "on the tick four after it was lit" );

			uint64_t hash = world::snapshot_hash ( game );

			world::snapshot_restore ( game, kept );

			for ( int64_t t = 5; t <= 8; t++ )
				driver_step ( game, plan, t );

			report.expect ( world::snapshot_hash ( game ) == hash, "going back and running the same ticks gives the same world" );

		}

		code::module_host_stop ( host );

	}

	code::load_release ( loaded );
	os::folder_remove_tree ( root );

}

void tests::driver_step ( world::world& game, world::schedule& plan, int64_t number ) {

	lathe::tick step;

	step.step = 0.5;
	step.number = number;
	stock::bytes_copy ( world::resource_add ( game, game.types.tick ), &step, sizeof ( lathe::tick ) );
	world::schedule_tick ( plan, game, nullptr );

}

void tests::driver_builds_only_what_changed ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "driver_builds_only_what_changed", tools, sdk, root ) )
		return;

	code::build_request asked;
	code::build_result made;

	build_write ( root, "game/game.h", driver_header ( ) );
	build_write ( root, "game/game.cpp", driver_code ( false ) );
	asked.name = stock::text ( "game" );
	asked.sources.push ( stock::path_join ( root, "game/game.h" ) );
	asked.sources.push ( stock::path_join ( root, "game/game.cpp" ) );
	asked.folder = stock::path_join ( root, "out" );
	asked.sdk = sdk;
	asked.debug_info = false;

	report.expect ( code::build_module ( tools, asked, made ) && made.compiled == 2 && made.linked, "the first build compiles everything" );
	report.expect ( code::build_module ( tools, asked, made ) && made.compiled == 0 && made.reused == 2 && !made.linked, "a second build has nothing to do" );

	build_write ( root, "game/game.cpp", stock::text ( stock::writer ( ).add ( driver_code ( false ) ).add ( "\nnamespace game { int warned ( ) { int unused = 1; return 0; } }\n" ).get ( ) ).get ( ) );
	report.expect ( code::build_module ( tools, asked, made ) && made.compiled == 1 && made.report.warnings == 1 && made.report.has ( "unused" ), "a warning is reported when its file compiles" );
	report.expect ( code::build_module ( tools, asked, made ) && made.compiled == 0 && made.report.warnings == 1 && made.report.has ( "unused" ), "and again when the file is reused, so an unchanged file keeps its warnings" );
	build_write ( root, "game/game.cpp", driver_code ( false ) );
	report.expect ( code::build_module ( tools, asked, made ) && made.compiled == 1 && made.report.warnings == 0, "fixing it clears them" );
	report.expect ( code::build_module ( tools, asked, made ) && made.compiled == 0 && made.report.warnings == 0, "for good" );

	build_write ( root, "game/game.cpp", driver_code ( true ) );
	report.expect ( code::build_module ( tools, asked, made ) && made.compiled == 1 && made.units [ 0 ].compiled && !made.units [ 1 ].compiled && made.linked, "a changed system compiles only its file, since the generated code did not change" );

	build_write ( root, "game/game.h", "#pragma once\n#include \"lathe.h\"\nnamespace game {\nstruct [[lathe::component]] mover { float speed = 4; int32_t lane = 0; float grip = 1; };\nstruct [[lathe::resource]] score { int64_t points = 0; };\nstruct [[lathe::event]] bumped { int32_t by = 1; };\n}\n" );
	report.expect ( code::build_module ( tools, asked, made ) && made.compiled == 2 && made.linked, "a changed header compiles both the file that includes it and the generated code" );

	asked.fresh = true;
	report.expect ( code::build_module ( tools, asked, made ) && made.compiled == 2 && made.reused == 0 && made.linked, "a fresh build compiles and links everything again, though nothing changed" );
	asked.fresh = false;
	report.expect ( code::build_module ( tools, asked, made ) && made.compiled == 0 && !made.linked, "and the next plain build finds it all up to date" );

	asked.optimize = true;
	report.expect ( code::build_module ( tools, asked, made ) && made.compiled == 2, "changed options compile everything again" );
	report.expect ( made.log.find ( "-O2" ) >= 0 && made.log.find ( os::system_now ( ) == os::system_kind::WINDOWS ? "/opt:ref" : "--gc-sections" ) >= 0, "and the commands are kept in the log" );
	report.expect ( os::folder_remove_tree ( root ) == os::file_error::NONE, "the test folder is removed" );

}

bool tests::driver_holds_number ( const stock::text& path, int32_t number ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE )
		return false;

	for ( int32_t i = 0; i + 4 <= bytes.count ( ); i++ )
		if ( stock::bytes_equal ( bytes.data ( ) + i, &number, 4 ) )
			return true;

	return false;

}

void tests::driver_optimizes_across_files ( check& report ) {

	code::toolset tools;
	code::build_request asked;
	code::build_result made;
	stock::text root;
	stock::text why;

	if ( !driver_prepare ( "driver_optimizes_across_files", tools, asked.sdk, root ) )
		return;

	build_write ( root, "game.h", "#pragma once\n#include \"lathe.h\"\nnamespace game {\nstruct [[lathe::resource]] score { int64_t points = 0; };\nint32_t blend ( int32_t value );\n}\n" );
	build_write ( root, "blend.cpp", "#include \"game.h\"\nint32_t game::blend ( int32_t value ) { return value * 7919 + 104729; }\n" );
	build_write ( root, "game.cpp", "#include \"game.h\"\nnamespace game {\n[[lathe::system ( tick )]]\nvoid count ( score& total ) { total.points = blend ( 3 ); }\n}\n" );
	asked.name = stock::text ( "game" );
	asked.sources.push ( stock::path_join ( root, "game.h" ) );
	asked.sources.push ( stock::path_join ( root, "blend.cpp" ) );
	asked.sources.push ( stock::path_join ( root, "game.cpp" ) );
	asked.folder = stock::path_join ( root, "plain" );

	bool plain = code::build_module ( tools, asked, made );

	report.expect ( plain && !driver_holds_number ( made.library, 128486 ), "a build for development calls from one file into another" );
	asked.folder = stock::path_join ( root, "whole" );
	asked.optimize = true;

	bool whole = code::build_module ( tools, asked, made );
	stock::writer said;

	code::problems_write ( made.report, said );
	report.expect ( whole && driver_holds_number ( made.library, 128486 ), whole ? "a build for shipping works the call out, though it is in another file" : said.get ( ) );

	{

		code::loaded_module held;
		bool loaded = whole && code::load_in_place ( made.library, held, why );

		report.expect ( loaded && held.entry, loaded ? "and the module loads" : why.get ( ) );

	}

	os::folder_remove_tree ( root );

}

void tests::driver_leaves_out_unused_code ( check& report ) {

	code::toolset tools;
	code::build_request asked;
	code::build_result made;
	stock::text root;
	stock::text why;

	if ( !driver_prepare ( "driver_leaves_out_unused_code", tools, asked.sdk, root ) )
		return;

	build_write ( root, "game.h", "#pragma once\n#include \"lathe.h\"\nnamespace game {\nstruct [[lathe::resource]] score { int64_t points = 0; };\nextern const int32_t spare_rows [ 4 ];\nint32_t spare ( int32_t value );\nint32_t deeper ( int32_t value );\n}\n" );
	build_write ( root, "spare.cpp", "#include \"game.h\"\nconst int32_t game::spare_rows [ 4 ] = { 73856093, 19349663, 83492791, 15485863 };\nint32_t game::spare ( int32_t value ) { return deeper ( value ) + spare_rows [ value & 3 ]; }\n" );
	build_write ( root, "deeper.cpp", "#include \"game.h\"\nint32_t game::deeper ( int32_t value ) { return value * 7451 + 104677; }\n" );
	build_write ( root, "game.cpp", "#include \"game.h\"\nnamespace game {\n[[lathe::system ( tick )]]\nvoid count ( score& total ) { total.points += 86028121; }\n}\n" );
	asked.name = stock::text ( "game" );
	asked.sources.push ( stock::path_join ( root, "game.h" ) );
	asked.sources.push ( stock::path_join ( root, "spare.cpp" ) );
	asked.sources.push ( stock::path_join ( root, "deeper.cpp" ) );
	asked.sources.push ( stock::path_join ( root, "game.cpp" ) );
	asked.folder = stock::path_join ( root, "plain" );

	bool plain = code::build_module ( tools, asked, made );

	report.expect ( plain && driver_holds_number ( made.library, 104677 ) && driver_holds_number ( made.library, 73856093 ), "a build for development keeps a function and a table nothing uses" );
	asked.folder = stock::path_join ( root, "whole" );
	asked.optimize = true;

	bool whole = code::build_module ( tools, asked, made );
	stock::writer said;

	code::problems_write ( made.report, said );
	report.expect ( whole && driver_holds_number ( made.library, 86028121 ), whole ? "a build for shipping keeps what a system does" : said.get ( ) );
	report.expect ( whole && !driver_holds_number ( made.library, 73856093 ), "it leaves out the table" );
	report.expect ( whole && !driver_holds_number ( made.library, 104677 ), "and the function only the unused one calls" );

	{

		code::loaded_module held;
		bool loaded = whole && code::load_in_place ( made.library, held, why );

		report.expect ( loaded && held.entry, loaded ? "and the module loads" : why.get ( ) );

	}

	os::folder_remove_tree ( root );

}

void tests::driver_reports_errors_with_places ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "driver_reports_errors_with_places", tools, sdk, root ) )
		return;

	code::build_request asked;
	code::build_result made;

	build_write ( root, "game.h", driver_header ( ) );
	build_write ( root, "game.cpp", "#include \"game.h\"\nnamespace game {\n[[lathe::system ( tick )]]\nvoid move ( const lathe::tick& now ) {\n\tfloat x = undefined_thing;\n}\n}\n" );
	asked.name = stock::text ( "game" );
	asked.sources.push ( stock::path_join ( root, "game.h" ) );
	asked.sources.push ( stock::path_join ( root, "game.cpp" ) );
	asked.folder = stock::path_join ( root, "out" );
	asked.sdk = sdk;
	asked.debug_info = false;

	bool built = code::build_module ( tools, asked, made );
	const code::problem* first = nullptr;

	for ( const code::problem& one : made.report.items )
		if ( !first && one.level == code::problem_level::ERROR )
			first = &one;

	report.expect ( !built && first && first->file.ends ( "game.cpp" ) && first->line == 5 && first->column == 12 && first->message.find ( "undefined_thing" ) >= 0, "a compile error comes back with its file, line and column" );
	report.expect ( !os::file_exists ( stock::path_join ( asked.folder, "game.dll" ) ), "and nothing is linked" );

	build_write ( root, "game.cpp", "#include \"game.h\"\nnamespace game {\n[[lathe::system]]\nvoid move ( const lathe::tick& now ) { }\n}\n" );
	report.expect ( !code::build_module ( tools, asked, made ) && made.report.has ( "needs its phase" ) && made.compiled == 0, "a reflection problem stops the build before clang runs" );

	build_write ( root, "game.cpp", "#include \"game.h\"\nnamespace game {\nvoid helper ( );\n[[lathe::system ( tick )]]\nvoid move ( const lathe::tick& now ) { helper ( ); }\n}\n" );
	report.expect ( !code::build_module ( tools, asked, made ) && made.report.has ( "undefined symbol" ), "a link error is reported too" );
	report.expect ( os::folder_remove_tree ( root ) == os::file_error::NONE, "the test folder is removed" );

}

void tests::driver_checks_code_not_saved ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "driver_checks_code_not_saved", tools, sdk, root ) )
		return;

	code::build_request asked;
	code::problems found;
	stock::text source;
	stock::text header;

	build_write ( root, "game.h", driver_header ( ) );
	build_write ( root, "game.cpp", "#include \"game.h\"\n" );
	source = stock::path_join ( root, "game.cpp" );
	header = stock::path_join ( root, "game.h" );
	asked.name = stock::text ( "game" );
	asked.sources.push ( header );
	asked.sources.push ( source );
	asked.folder = stock::path_join ( root, "out" );
	asked.sdk = sdk;

	report.expect ( code::checking_run ( tools.clang, asked, source, stock::text ( "#include \"game.h\"\nnamespace game {\nint one ( ) {\n\treturn missing_name;\n}\n}\n" ), found ), "text that is not saved can be checked" );
	report.expect ( found.errors == 1 && found.items.count ( ) >= 1 && found.items [ 0 ].file == source && found.items [ 0 ].line == 4 && found.items [ 0 ].column == 9 && found.items [ 0 ].message.find ( "missing_name" ) >= 0, "its error comes back on the file being edited, at its line and column, with its includes found beside it" );

	code::checking_run ( tools.clang, asked, source, stock::text ( "#include \"game.h\"\nnamespace game {\nint one ( ) {\n\tint unused = 2;\n\treturn 1;\n}\n}\n" ), found );
	report.expect ( found.errors == 0 && found.warnings == 1 && found.items [ 0 ].line == 4, "and so do warnings" );

	code::checking_run ( tools.clang, asked, source, stock::text ( "#include \"game.h\"\nnamespace game {\nint one ( ) { return 1; }\n}\n" ), found );
	report.expect ( found.items.empty ( ), "good code has nothing to say" );

	code::checking_run ( tools.clang, asked, header, stock::text ( driver_header ( ) ), found );
	report.expect ( found.items.empty ( ), "a header checks alone, without a warning for its #pragma once" );
	report.expect ( !os::file_exists ( asked.folder ), "and checking writes nothing" );
	report.expect ( os::folder_remove_tree ( root ) == os::file_error::NONE, "the test folder is removed" );

}

void tests::driver_analyzes_a_module ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;
	stock::text why;

	if ( !driver_prepare ( "driver_analyzes_a_module", tools, sdk, root ) )
		return;

	code::analysis_run run;

	build_write ( root, "game.h", "#pragma once\n#include \"lathe.h\"\nnamespace game {\nint read ( int* from, int count );\nint share ( int total, int count );\n}\n" );
	build_write ( root, "read.cpp", "#include \"game.h\"\nint game::read ( int* from, int count ) {\n\tint* none = nullptr;\n\tif ( count == 7 )\n\t\treturn *none;\n\treturn from [ 0 ];\n}\n" );
	build_write ( root, "share.cpp", "#include \"game.h\"\nint game::share ( int total, int count ) {\n\tif ( count == 0 )\n\t\treturn total / count;\n\treturn total;\n}\n" );

	report.expect ( code::analyzing_prepare ( run, root, why ), "a folder of code is ready to be analyzed" );
	report.expect ( code::analyzing_start ( run ) && !code::analyzing_start ( run ), "one analysis runs at a time" );
	run.worker.join ( );
	report.expect ( code::analyzing_take ( run ) && !run.busy && run.files == 2 && run.missed == 0, "every source file is read" );
	report.expect ( run.found.warnings == 2 && run.found.errors == 0, "both mistakes are found" );
	report.expect ( run.found.has ( "null pointer" ) && run.found.has ( "Division by zero" ), "an empty pointer and a division by zero" );
	report.expect ( !run.found.has ( "[core." ), "without the name of the rule" );
	report.expect ( run.found.has ( "Assuming 'count' is equal to 7" ) && !run.found.has ( "Taking true branch" ), "with what leads there, said once" );

	int32_t before = run.found.items.count ( );
	code::problems again = run.found;

	code::analyzing_join ( run.found, again );
	report.expect ( again.items.count ( ) == before, "what is known already is not listed twice" );
	report.expect ( code::analyzing_said ( run ) == "Analyzed 2 files: 2 problems", "and the count is said" );
	report.expect ( os::folder_remove_tree ( root ) == os::file_error::NONE, "the test folder is removed" );

}

void tests::driver_record_shape ( void* given, const lathe::shape& one ) {

	driver_record& into = *static_cast < driver_record* > ( given );

	into.shapes++;
	into.last_size = one.size [ 0 ];

}

void tests::driver_record_line ( void* given, float x0, float y0, float x1, float y1, float width, const float* color ) {

	static_cast < driver_record* > ( given )->lines++;

}

float tests::driver_record_text ( void* given, const char* words, float size, float x, float y, lathe::align how, const float* color ) {

	driver_record& into = *static_cast < driver_record* > ( given );

	into.texts++;
	into.words = stock::text ( words );

	return size * 2.5f;

}

void tests::driver_record_push ( void* given, const float* affine ) {

	static_cast < driver_record* > ( given )->pushes++;

}

void tests::driver_record_pop ( void* given ) {

	static_cast < driver_record* > ( given )->pops++;

}

void tests::driver_record_context ( void* given, const char* name, bool on ) {

	static_cast < driver_record* > ( given )->context = stock::writer ( ).add ( name ).add ( on ? " on" : " off" ).take ( );

}

bool tests::driver_record_control ( void*, const char* action, int32_t player, lathe::control& out ) {

	out.x = stock::equal ( action, "gas" ) && player == 0 ? 0.5f : 0.0f;

	return true;

}

void tests::driver_record_shake ( void* given, const lathe::pad_shake& one ) {

	static_cast < driver_record* > ( given )->shaken = one;

}

bool tests::driver_record_down ( void*, const char* name, bool mouse ) {

	return !mouse && stock::equal ( name, "W" );

}

bool tests::driver_record_pad ( void*, int32_t pad, lathe::pad_look& out ) {

	out.buttons = pad == 1 ? 1ull << lathe::PAD_START : 0ull;

	return true;

}

void tests::driver_record_light ( void* given, const lathe::vector3& color, int32_t pad ) {

	if ( pad == 1 )
		static_cast < driver_record* > ( given )->lit = color;

}

void tests::driver_record_trigger ( void* given, const lathe::pad_trigger& one ) {

	static_cast < driver_record* > ( given )->pulled = one;

}

void tests::driver_record_force ( void* given, const lathe::pad_force& one ) {

	static_cast < driver_record* > ( given )->steered = one;

}

void tests::driver_record_phone ( void*, uint32_t which, lathe::phone_look& out ) {

	if ( which == lathe::PHONE_PLACE )
		out.place = { lathe::PHONE_KNOWN, 0.75 };
	else
		out.heading = { lathe::PHONE_KNOWN, 0.5f };

}

void tests::driver_record_online ( void* given, const lathe::online_request& one ) {

	static_cast < driver_record* > ( given )->asked = one;

}

void tests::driver_record_mark ( void* given, const char* name, float before, float after ) {

	static_cast < driver_record* > ( given )->marked = stock::writer ( ).add ( name ).add ( " " ).fixed ( before, 1 ).add ( " " ).fixed ( after, 1 ).take ( );

}

void tests::driver_record_report ( void* given, const code::module_report& one ) {

	stock::writer out;

	out.add ( one.system ).add ( " " ).add ( play::telling_level_name ( one.level ) ).letter ( ' ' );
	play::telling_write ( *one.from->in, one.words, one.given, one.count, out );
	static_cast < driver_record* > ( given )->reported = out.take ( );

}

bool tests::driver_record_seat ( void* given, const lathe::seat_request& one ) {

	driver_record& into = *static_cast < driver_record* > ( given );

	into.right = stock::text ( one.right );

	return one.act == lathe::seat_act::ALLOWED && one.slot == 3;

}

void tests::driver_record_sound ( void* given, const char* name, float volume, float pitch ) {

	driver_record& into = *static_cast < driver_record* > ( given );

	into.sounds++;
	into.played = stock::text ( name );
	into.pitch = pitch;

}

void tests::driver_draws_and_plays_through_the_sdk ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "driver_draws_and_plays_through_the_sdk", tools, sdk, root ) )
		return;

	code::loaded_module loaded;
	code::build_request asked;
	code::build_result made;
	stock::text why;

	build_write ( root, "game.h", "#pragma once\n#include \"lathe.h\"\nnamespace game {\nstruct [[lathe::component]] mover { float speed = 4; int32_t lane = 0; };\nstruct [[lathe::event]] bumped { int32_t by = 1; };\n}\n" );
	build_write ( root, "game.cpp",
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void bump ( lathe::emit < bumped > tell, lathe::seats who, lathe::replay tape, lathe::report log ) {\n\tbumped one;\n\tlog.warning ( \"bumped {} of {}\", 2, \"three\" );\n\ttape.mark ( \"bump\", 1.5f );\n\tone.by = who.allowed ( 3, \"kick\" ) ? 2 : 1;\n\ttell ( one );\n}\n"
		"[[lathe::system ( after_tick )]]\n"
		"void ring ( lathe::events < bumped > heard, lathe::sounds noise ) {\n\tfor ( const bumped& one : heard )\n\t\tnoise.play ( \"bump\", 0.5f, static_cast < float > ( one.by ) );\n}\n"
		"[[lathe::system ( frame )]]\n"
		"void gather ( lathe::online party ) {\n\tparty.host ( 28000 );\n}\n"
		"[[lathe::system ( frame )]]\n"
		"void grip ( lathe::controls held ) {\n\theld.context_on ( \"car\", false );\n\tif ( held.read ( \"gas\" ).x == 0.5f )\n\t\theld.shake ( 0.25f, 1.0f, 2.0f );\n\tif ( held.key ( \"W\" ) && !held.mouse ( \"left\" ) && held.pad ( 1 ).down ( lathe::PAD_START ) ) {\n\t\theld.light ( { 1.0f, 0.5f, 0.0f }, 1 );\n\t\theld.trigger ( { .right = false, .feel = lathe::TRIGGER_SNAP, .from = 0.2f } );\n\t\theld.force ( { .push = -held.heading ( ).degrees, .center = static_cast < float > ( held.place ( ).latitude ), .drag = 0.25f } );\n\t}\n}\n"
		"[[lathe::system ( draw )]]\n"
		"void paint ( lathe::query < const lathe::position&, const mover& > shown, const lathe::view& seen, lathe::draw out ) {\n"
		"\tconst float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };\n"
		"\tconst float place [ 6 ] = { 2.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f };\n"
		"\tout.push ( place );\n"
		"\tfor ( auto [ at, how ] : shown )\n"
		"\t\tout.circle ( static_cast < float > ( at.value.x ), static_cast < float > ( at.value.y ), how.speed * seen.blend + lathe::sin ( 0.0f ) + lathe::cos ( 0.0f ), white );\n"
		"\tout.line ( 0.0f, 0.0f, 10.0f, 10.0f, 1.0f, white );\n"
		"\tfloat wide = out.text ( \"SCORE\", 16.0f, 0.0f, 0.0f, lathe::align::LEFT, white );\n"
		"\tout.rectangle ( 0.0f, 20.0f, wide, 4.0f, white );\n"
		"\tout.pop ( );\n"
		"}\n"
		"}\n" );
	asked.name = stock::text ( "game" );
	asked.sources.push ( stock::path_join ( root, "game.h" ) );
	asked.sources.push ( stock::path_join ( root, "game.cpp" ) );
	asked.folder = stock::path_join ( root, "out" );
	asked.sdk = sdk;
	asked.debug_info = false;

	bool built = code::build_module ( tools, asked, made );
	bool opened = built && code::load_module ( made.library, 1, loaded, why );

	if ( !report.expect ( built && opened, why.empty ( ) ? "a module that draws and plays sounds builds and loads" : why.get ( ) ) ) {

		stock::writer said;

		code::problems_write ( made.report, said );
		report.expect ( false, said.get ( ) );
		code::load_release ( loaded );
		os::folder_remove_tree ( root );

		return;

	}

	{

		world::world game;
		world::schedule plan;
		code::module_host host;
		driver_record seen;

		world::world_start ( game );
		code::module_host_start ( host, game, plan );
		host.output.given = &seen;
		host.output.shape = driver_record_shape;
		host.output.line = driver_record_line;
		host.output.text = driver_record_text;
		host.output.push = driver_record_push;
		host.output.pop = driver_record_pop;
		host.output.sound = driver_record_sound;
		host.output.party = &seen;
		host.output.online_ask = driver_record_online;
		host.output.desk = &seen;
		host.output.control_context = driver_record_context;
		host.output.control_read = driver_record_control;
		host.output.control_shake = driver_record_shake;
		host.output.control_down = driver_record_down;
		host.output.control_pad = driver_record_pad;
		host.output.control_light = driver_record_light;
		host.output.control_trigger = driver_record_trigger;
		host.output.control_force = driver_record_force;
		host.output.control_phone = driver_record_phone;
		host.output.rewinder = &seen;
		host.output.seat_ask = driver_record_seat;
		host.output.recorder = &seen;
		host.output.mark = driver_record_mark;
		host.output.teller = &seen;
		host.output.report = driver_record_report;

		bool registered = code::module_register ( host, loaded.entry, why ) && world::schedule_build ( plan );

		if ( report.expect ( registered, why.empty ( ) ? "the module registers" : why.get ( ) ) ) {

			const int32_t both [ 2 ] = { world::types_find ( game.types, "position" ), world::types_find ( game.types, "game::mover" ) };
			lathe::view shown;

			for ( int32_t i = 0; i < 3; i++ )
				world::world_create_with ( game, both, 2 );

			shown.width = 640;
			shown.height = 360;
			shown.blend = 0.5f;
			stock::bytes_copy ( world::resource_add ( game, world::types_find ( game.types, "view" ) ), &shown, sizeof ( lathe::view ) );
			world::schedule_tick ( plan, game, nullptr );
			world::schedule_run_phase ( plan, game, world::phase::FRAME, nullptr );
			world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );

			report.expect ( seen.asked.act == lathe::online_act::HOST && seen.asked.port == 28000 && !seen.asked.only_here, "a frame system asks to host a game" );
			report.expect ( seen.context == "car off" && seen.shaken.low == 0.25f && seen.shaken.high == 1.0f && seen.shaken.seconds == 2.0f && seen.shaken.fade && seen.shaken.pad == -1, "another turns a context off, reads an action by name and shakes the pad" );
			report.expect ( seen.lit.x == 1.0f && seen.lit.y == 0.5f && !seen.pulled.right && seen.pulled.feel == lathe::TRIGGER_SNAP && seen.pulled.from == 0.2f && seen.pulled.pad == -1 && seen.steered.push == -0.5f && seen.steered.center == 0.75f && seen.steered.drag == 0.25f, "reads a key and a pad, colors its light, gives a trigger its feel and pulls a wheel as a phone's place and heading say" );
			report.expect ( seen.marked == "bump 1.5 3.0", "and marks a moment for the recording" );
			report.expect ( seen.reported == "bump warning bumped 2 of three" || seen.reported == "game::bump warning bumped 2 of three", "and writes a warning to the log" );
			report.expect ( seen.right == "kick", "a tick system asks what a player may do" );
			report.expect ( seen.sounds == 1 && seen.played == "bump" && seen.pitch == 2.0f, "an event sent on the tick plays a sound after it" );
			report.expect ( seen.shapes == 4 && seen.lines == 1 && seen.texts == 1 && seen.words == "SCORE" && seen.pushes == 1 && seen.pops == 1, "the draw system paints shapes, a line and text inside a transform" );
			report.expect ( seen.last_size == 40.0f, "text measures come back to the module, which sizes a bar by them" );

		}

		code::module_host_stop ( host );

	}

	code::load_release ( loaded );
	os::folder_remove_tree ( root );

}

void tests::driver_record_guard ( void* given, const code::module_report& one ) {

	stock::list < stock::text >& into = *static_cast < stock::list < stock::text >* > ( given );
	stock::writer out;

	play::telling_write ( *one.from->in, one.words, one.given, one.count, out );
	into.push ( out.take ( ) );

}

void tests::driver_guards_code_that_plays ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "driver_guards_code_that_plays", tools, sdk, root ) )
		return;

	code::loaded_module loaded;
	code::build_request asked;
	code::build_result made;
	stock::text why;

	build_write ( root, "game.h", "#pragma once\n#include \"lathe.h\"\nnamespace game {\nstruct [[lathe::resource]] tally { int32_t at = 5; int32_t large = 2147483647; int32_t kept = 0; };\n}\n" );
	build_write ( root, "game.cpp", "#include \"game.h\"\nnamespace game {\n[[lathe::system ( tick )]]\nvoid count ( tally& now ) {\n\tconst int32_t few [ 4 ] = { 1, 2, 3, 4 };\n\tint32_t at = now.at;\n\tnow.kept = few [ at ];\n\tnow.kept += now.large + 1 < 0 ? 1 : 0;\n}\n}\n" );
	asked.name = stock::text ( "game" );
	asked.sources.push ( stock::path_join ( root, "game.h" ) );
	asked.sources.push ( stock::path_join ( root, "game.cpp" ) );
	asked.folder = stock::path_join ( root, "out" );
	asked.sdk = sdk;
	asked.guarded = true;

	bool built = code::build_module ( tools, asked, made );
	bool opened = built && code::load_module ( made.library, 1, loaded, why );
	stock::writer said;

	code::problems_write ( made.report, said );

	if ( report.expect ( built && opened, built ? why.get ( ) : said.get ( ) ) ) {

		world::world game;
		world::schedule plan;
		code::module_host host;
		stock::list < stock::text > told;

		world::world_start ( game );
		code::module_host_start ( host, game, plan );
		host.output.teller = &told;
		host.output.report = driver_record_guard;

		bool registered = code::module_register ( host, loaded.entry, why ) && world::schedule_build ( plan );

		if ( report.expect ( registered, why.empty ( ) ? "a guarded module registers" : why.get ( ) ) ) {

			world::schedule_tick ( plan, game, nullptr );
			world::schedule_tick ( plan, game, nullptr );

			report.expect ( told.count ( ) == 2, "two mistakes are told once each, however often they happen" );
			report.expect ( told.count ( ) == 2 && told [ 0 ].find ( "game.cpp(7," ) >= 0 && told [ 0 ].find ( "an index outside its array" ) >= 0, "a bad index, with its file and line" );
			report.expect ( told.count ( ) == 2 && told [ 1 ].find ( "game.cpp(8," ) >= 0 && told [ 1 ].find ( "a sum does not fit its type" ) >= 0, "and a sum that is too large" );

		}

		code::module_host_stop ( host );

	}

	code::load_release ( loaded );
	os::folder_remove_tree ( root );

}

void tests::driver_writes_compile_commands_and_a_project ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "driver_writes_compile_commands_and_a_project", tools, sdk, root ) )
		return;

	code::build_request asked;
	code::build_result made;

	build_write ( root, "game/game.h", driver_header ( ) );
	build_write ( root, "game/game.cpp", driver_code ( false ) );
	code::build_gather_folder ( stock::path_join ( root, "game" ), asked );
	asked.name = stock::text ( "game" );
	asked.folder = stock::path_join ( root, "out" );
	asked.sdk = sdk;
	asked.debug_info = false;

	report.expect ( code::build_module ( tools, asked, made ), "the module builds" );

	stock::list < uint8_t > bytes;
	stock::json_document commands;
	bool read = os::file_load ( stock::path_join ( asked.folder, PROJECTS_COMMANDS ), bytes ) == os::file_error::NONE && stock::json_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), commands );
	int32_t entries = 0;
	bool shaped = read;

	for ( int32_t i = 0; read && i < 8; i++ ) {

		int32_t item = stock::json_item ( commands, 0, i );

		if ( item < 0 )
			break;

		int32_t arguments = stock::json_member ( commands, item, "arguments" );
		const char* file = stock::json_text_of ( commands, stock::json_member ( commands, item, "file" ) );
		const char* clang = stock::json_text_of ( commands, stock::json_item ( commands, arguments, 0 ) );

		shaped = shaped && file && stock::text ( file ).ends ( ".cpp" ) && clang && stock::text ( clang ).ends ( code::tool_file ( TOOLS_CLANG ).get ( ) ) && stock::json_member ( commands, item, "directory" ) >= 0;
		entries++;

	}

	report.expect ( read && entries == 2 && shaped, "compile_commands.json lists both files with the exact clang command" );

	stock::list < uint8_t > project_bytes;
	stock::xml_document project;
	bool parsed = os::file_load ( stock::path_join ( asked.folder, "game.vcxproj" ), project_bytes ) == os::file_error::NONE && stock::xml_read ( reinterpret_cast < const char* > ( project_bytes.data ( ) ), project_bytes.count ( ), project );
	stock::text written ( reinterpret_cast < const char* > ( project_bytes.data ( ) ), project_bytes.count ( ) );

	report.expect ( parsed && written.find ( "<ConfigurationType>Makefile</ConfigurationType>" ) >= 0 && written.find ( "<NMakeBuildCommandLine>" ) >= 0 && written.find ( "build game" ) >= 0, "a Visual Studio project that builds through lathe build" );
	report.expect ( written.find ( "<ClCompile Include=" ) >= 0 && written.find ( "game.cpp" ) >= 0 && written.find ( "<ClInclude Include=" ) >= 0 && written.find ( "LATHE_MODULE=1" ) >= 0, "with the module's files and the SDK for the editor's code help" );
	report.expect ( code::projects_guid ( stock::text ( "game" ) ) == code::projects_guid ( stock::text ( "game" ) ).get ( ) && code::projects_guid ( stock::text ( "game" ) ).size ( ) == 38 && !( code::projects_guid ( stock::text ( "game" ) ) == code::projects_guid ( stock::text ( "other" ) ) ), "the project's id is the same on every build and differs between modules" );
	report.expect ( written.find ( "<LocalDebuggerCommand>" ) >= 0 && written.find ( os::system_now ( ) == os::system_kind::WINDOWS ? "lathe.exe</LocalDebuggerCommand>" : "lathe</LocalDebuggerCommand>" ) >= 0 && written.find ( "<LocalDebuggerCommandArguments>--editor" ) >= 0, "F5 in Visual Studio starts the windowed editor under the debugger" );

	stock::list < uint8_t > solution_bytes;
	bool solved = os::file_load ( code::projects_solution_path ( asked ), solution_bytes ) == os::file_error::NONE;
	stock::text solution ( reinterpret_cast < const char* > ( solution_bytes.data ( ) ), solution_bytes.count ( ) );

	report.expect ( solved && solution.starts ( "Microsoft Visual Studio Solution File, Format Version 12.00" ) && solution.find ( "\"game.vcxproj\"" ) >= 0 && solution.find ( code::projects_guid ( stock::text ( "game" ) ).get ( ) ) >= 0 && solution.find ( ".Debug|x64.Build.0 = Debug|x64" ) >= 0, "and a solution holding the project, named after the build folder, opens it" );
	report.expect ( os::file_exists ( code::workspaces_path ( asked ) ), "and a Visual Studio Code workspace lies beside it" );
	os::folder_remove_tree ( root );

}

void tests::driver_describes_a_code_workspace ( check& report ) {

	code::build_request asked;

	asked.name = stock::text ( "game" );
	asked.folder = stock::text ( "C:/my games/out" );
	asked.launch = stock::text ( "--editor \"C:/my games/first game\" --scene start" );
	asked.sources.push ( stock::text ( "C:/my games/code/player/player.cpp" ) );
	asked.sources.push ( stock::text ( "C:/my games/code/doors/doors.cpp" ) );

	report.expect ( code::workspaces_path ( asked ) == "C:/my games/out/out.code-workspace", "the workspace is named after the build folder" );
	report.expect ( code::workspaces_source_folder ( asked ) == "C:/my games/code", "it opens the nearest folder that holds every source" );

	for ( int32_t system = 0; system < 2; system++ ) {

		bool windows = system == 0;
		stock::writer out;
		stock::json_document read;

		code::workspaces_write ( asked, stock::text ( "C:/lathe/lathe.com" ), stock::text ( "C:/lathe/lathe.exe" ), windows, out );

		if ( !report.expect ( stock::json_read ( out.get ( ), out.size ( ), read ), "the workspace is JSON" ) )
			return;

		int32_t task = stock::json_item ( read, stock::json_member ( read, stock::json_member ( read, 0, "tasks" ), "tasks" ), 0 );
		int32_t run = stock::json_item ( read, stock::json_member ( read, stock::json_member ( read, 0, "launch" ), "configurations" ), 0 );
		int32_t built = stock::json_member ( read, task, "args" );
		int32_t started = stock::json_member ( read, run, "args" );
		const char* command = stock::json_text_of ( read, stock::json_member ( read, task, "command" ) );
		const char* label = stock::json_text_of ( read, stock::json_member ( read, task, "label" ) );
		const char* before = stock::json_text_of ( read, stock::json_member ( read, run, "preLaunchTask" ) );
		const char* program = stock::json_text_of ( read, stock::json_member ( read, run, "program" ) );
		const char* debugger = stock::json_text_of ( read, stock::json_member ( read, run, "type" ) );
		const char* source = stock::json_text_of ( read, stock::json_item ( read, built, 2 ) );
		const char* project = stock::json_text_of ( read, stock::json_item ( read, started, 1 ) );

		report.expect ( command && stock::text ( command ) == "C:/lathe/lathe.com" && source && stock::text ( source ) == "C:/my games/code/player/player.cpp", "its build task runs lathe build with the module's files" );
		report.expect ( label && before && stock::text ( label ) == before && program && stock::text ( program ) == "C:/lathe/lathe.exe", "F5 builds first, then starts the windowed editor" );
		report.expect ( project && stock::text ( project ) == "C:/my games/first game" && stock::json_item ( read, started, 4 ) < 0, "a quoted path with spaces stays one argument" );
		report.expect ( debugger && stock::text ( debugger ) == ( windows ? "cppvsdbg" : "cppdbg" ), "it names the debugger of the system it was written on" );

	}

}

void tests::driver_tests ( suite& into ) {

	into.add ( "driver_reads_dependency_files", driver_reads_dependency_files );
	into.add ( "driver_reads_clang_and_lld_diagnostics", driver_reads_clang_and_lld_diagnostics );
	into.add ( "driver_builds_loads_and_runs_a_module", driver_builds_loads_and_runs_a_module );
	into.add ( "driver_tells_what_components_came_and_went", driver_tells_what_components_came_and_went );
	into.add ( "driver_sends_events_after_a_time", driver_sends_events_after_a_time );
	into.add ( "driver_builds_only_what_changed", driver_builds_only_what_changed );
	into.add ( "driver_optimizes_across_files", driver_optimizes_across_files );
	into.add ( "driver_leaves_out_unused_code", driver_leaves_out_unused_code );
	into.add ( "driver_reports_errors_with_places", driver_reports_errors_with_places );
	into.add ( "driver_checks_code_not_saved", driver_checks_code_not_saved );
	into.add ( "driver_analyzes_a_module", driver_analyzes_a_module );
	into.add ( "driver_guards_code_that_plays", driver_guards_code_that_plays );
	into.add ( "driver_draws_and_plays_through_the_sdk", driver_draws_and_plays_through_the_sdk );
	into.add ( "driver_writes_compile_commands_and_a_project", driver_writes_compile_commands_and_a_project );
	into.add ( "driver_describes_a_code_workspace", driver_describes_a_code_workspace );

}