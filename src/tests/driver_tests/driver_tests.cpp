#include "tests/driver_tests/driver_tests.h"
#include "tests/build_tests/build_tests.h"
#include "code/build/depends/depends.h"
#include "code/build/diagnostics/diagnostics.h"
#include "code/loader/load/load.h"
#include "code/loader/host/host.h"
#include "world/resources/resources.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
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

		build_skipped ( test, "clang and lld are not installed" );

		return false;

	}

	if ( !code::build_sdk_folder ( sdk ) ) {

		build_skipped ( test, "the SDK is not beside this program" );

		return false;

	}

	return os::folder_temp_make ( "lathe-driver", root ) == os::file_error::NONE;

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

	build_write ( root, "game/game.cpp", driver_code ( true ) );
	report.expect ( code::build_module ( tools, asked, made ) && made.compiled == 1 && made.units [ 0 ].compiled && !made.units [ 1 ].compiled && made.linked, "a changed system compiles only its file, since the generated code did not change" );

	build_write ( root, "game/game.h", "#pragma once\n#include \"lathe.h\"\nnamespace game {\nstruct [[lathe::component]] mover { float speed = 4; int32_t lane = 0; float grip = 1; };\nstruct [[lathe::resource]] score { int64_t points = 0; };\nstruct [[lathe::event]] bumped { int32_t by = 1; };\n}\n" );
	report.expect ( code::build_module ( tools, asked, made ) && made.compiled == 2 && made.linked, "a changed header compiles both the file that includes it and the generated code" );

	asked.optimize = true;
	report.expect ( code::build_module ( tools, asked, made ) && made.compiled == 2, "changed options compile everything again" );
	report.expect ( made.log.find ( "-O2" ) >= 0 && made.log.find ( "/opt:ref" ) >= 0, "and the commands are kept in the log" );
	report.expect ( os::folder_remove_tree ( root ) == os::file_error::NONE, "the test folder is removed" );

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

void tests::driver_tests ( suite& into ) {

	into.add ( "driver_reads_dependency_files", driver_reads_dependency_files );
	into.add ( "driver_reads_clang_and_lld_diagnostics", driver_reads_clang_and_lld_diagnostics );
	into.add ( "driver_builds_loads_and_runs_a_module", driver_builds_loads_and_runs_a_module );
	into.add ( "driver_builds_only_what_changed", driver_builds_only_what_changed );
	into.add ( "driver_reports_errors_with_places", driver_reports_errors_with_places );

}