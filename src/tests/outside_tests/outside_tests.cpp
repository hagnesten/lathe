#include "tests/outside_tests/outside_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "code/build/outside/outside.h"
#include "code/loader/load/load.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/machine/machine.h"
#include "os/process/spawn/spawn.h"
#include "ship/bundle/bundle.h"
#include "ship/player/player.h"
#include "world/cells/cells.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

const char* tests::outside_words ( ) {

	return
		"lathe libraries 1\n"
		"include \"../tone/include\"\n"
		"link windows \"../tone/tone.lib\"\n"
		"ship windows \"../tone/tone.dll\"\n"
		"link linux \"../tone/libtone.so\"\n"
		"ship linux \"../tone/libtone.so\"\n";

}

bool tests::outside_run ( const stock::text& program, const stock::list < stock::text >& arguments ) {

	os::spawn_hub hub;
	os::process child;
	os::spawn_settings settings;

	settings.program = program;
	settings.arguments = arguments;

	return child.start ( settings, &hub ) && child.wait ( BUILD_WAIT ) && child.exit_code ( ) == 0;

}

bool tests::outside_make ( const code::toolset& tools, const stock::text& root ) {

	bool windows = os::system_now ( ) == os::system_kind::WINDOWS;
	stock::text source = stock::path_join ( root, "tone/tone.c" );
	stock::text object = stock::path_join ( root, "tone/tone.o" );
	stock::text library = stock::path_join ( root, windows ? "tone/tone.dll" : "tone/libtone.so" );
	stock::list < stock::text > compile;
	stock::list < stock::text > link;

	build_write ( root, "tone/include/tone.h",
		"#pragma once\n"
		"#include <stddef.h>\n"
		"#ifdef __cplusplus\n"
		"extern \"C\" {\n"
		"#endif\n"
		"int tone_sum ( const int* values, size_t count );\n"
		"#ifdef __cplusplus\n"
		"}\n"
		"#endif\n" );
	build_write ( root, "tone/tone.c",
		"#include <stddef.h>\n"
		"#if defined ( _WIN32 )\n"
		"__declspec ( dllexport )\n"
		"#endif\n"
		"int tone_sum ( const int* values, size_t count ) {\n"
		"\tint sum = 0;\n"
		"\tfor ( size_t i = 0; i < count; i++ )\n"
		"\t\tsum += values [ i ];\n"
		"\treturn sum;\n"
		"}\n" );
	compile.push ( stock::text ( windows ? "--target=x86_64-pc-windows-msvc" : "--target=x86_64-unknown-linux-gnu" ) );
	compile.push ( stock::text ( "-O1" ) );
	compile.push ( stock::text ( "-ffreestanding" ) );
	compile.push ( stock::text ( "-fno-stack-protector" ) );

	if ( !windows )
		compile.push ( stock::text ( "-fPIC" ) );

	compile.push ( stock::text ( "-c" ) );
	compile.push ( source );
	compile.push ( stock::text ( "-o" ) );
	compile.push ( object );

	if ( windows ) {

		link.push ( stock::text ( "/nologo" ) );
		link.push ( stock::text ( "/dll" ) );
		link.push ( stock::text ( "/noentry" ) );
		link.push ( stock::text ( "/nodefaultlib" ) );
		link.push ( stock::writer ( ).add ( "/out:" ).add ( library ).take ( ) );
		link.push ( stock::writer ( ).add ( "/implib:" ).add ( stock::path_join ( root, "tone/tone.lib" ) ).take ( ) );

	} else {

		link.push ( stock::text ( "-shared" ) );
		link.push ( stock::text ( "-soname=libtone.so" ) );
		link.push ( stock::text ( "-o" ) );
		link.push ( library );

	}

	link.push ( object );

	return outside_run ( tools.clang, compile ) && outside_run ( tools.lld, link ) && os::file_exists ( library );

}

void tests::outside_ask ( const stock::text& root, const stock::text& sdk, code::build_compiler compiler, code::build_request& out ) {

	out = code::build_request ( );
	out.name = stock::text ( "game" );
	out.folder = stock::path_join ( root, compiler == code::build_compiler::LATHE ? "own" : "clang" );
	out.sdk = sdk;
	out.compiler = compiler;
	code::build_gather_folder ( stock::path_join ( root, "game" ), out );

}

int32_t tests::outside_plays ( check& report, const stock::text& library ) {

	code::loaded_module loaded;
	stock::text why;
	int32_t sum = 0;

	if ( report.expect ( code::load_module ( library, 1, loaded, why ), why.empty ( ) ? "the module loads with its library" : why.get ( ) ) ) {

		world::world game;
		world::schedule plan;
		code::module_host host;

		world::world_start ( game );
		code::module_host_start ( host, game, plan );

		if ( report.expect ( code::module_register ( host, loaded.entry, why ) && world::schedule_build ( plan ), why.get ( ) ) ) {

			driver_step ( game, plan, 1 );
			world::cells_resource ( game, world::types_find ( game.types, "game::total" ), sum );

		}

		code::module_host_stop ( host );

	}

	code::load_release ( loaded );

	return sum;

}

void tests::outside_game ( const stock::text& root ) {

	build_write ( root, "game/game.h",
		"#pragma once\n"
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"struct [[lathe::resource]] total { int32_t sum = 0; };\n"
		"}\n" );
	build_write ( root, "game/game.cpp",
		"#include \"game.h\"\n"
		"#include \"tone.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void add ( total& made ) {\n"
		"\tconst int values [ 3 ] = { 4, 8, 30 };\n"
		"\tmade.sum = tone_sum ( values, 3 );\n"
		"}\n"
		"}\n" );
	build_write ( root, "game/" OUTSIDE_FILE, outside_words ( ) );

}

void tests::outside_libraries_link_load_and_run ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "outside_libraries_link_load_and_run", tools, sdk, root ) )
		return;

	outside_game ( root );

	if ( report.expect ( outside_make ( tools, root ), "a library that is not Lathe's is built" ) ) {

		const code::build_compiler compilers [ 2 ] = { code::build_compiler::CLANG, code::build_compiler::LATHE };

		for ( code::build_compiler compiler : compilers ) {

			const char* name = compiler == code::build_compiler::LATHE ? "Lathe's compiler" : "clang";
			code::build_request asked;
			code::build_result made;
			stock::writer said;

			outside_ask ( root, sdk, compiler, asked );

			bool built = code::build_module ( tools, asked, made );

			code::problems_write ( made.report, said );

			if ( !report.expect ( built, stock::writer ( ).add ( name ).add ( " links a module with it: " ).add ( said.get ( ), said.size ( ) ).get ( ) ) )
				continue;

			report.expect ( made.ships.count ( ) == 1 && os::file_exists ( made.ships [ 0 ] ) && stock::path_parent ( made.ships [ 0 ] ) == stock::path_parent ( made.library ), "the library lies beside the module" );
			report.same ( outside_plays ( report, made.library ), 42, stock::writer ( ).add ( "a module built by " ).add ( name ).add ( " calls it" ).get ( ) );
			report.expect ( code::build_module ( tools, asked, made ) && made.compiled == 0 && !made.linked, "and nothing is built again without a change" );

		}

	}

	os::folder_remove_tree ( root );

}

void tests::outside_libraries_ship_with_the_game ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	ship::ship_result made;
	stock::text root;
	stock::text why;

	if ( !driver_prepare ( "outside_libraries_ship_with_the_game", tools, asked.sdk, root ) )
		return;

	outside_game ( root );
	build_write ( root, "level.scene", "lathe scene 1\n@1 entity\n" );
	os::program_path ( asked.program );
	asked.name = stock::text ( "Adder" );
	asked.scene = stock::path_join ( root, "level.scene" );
	asked.module = stock::path_join ( root, "game" );
	asked.content = root;
	asked.out = stock::path_join ( root, "shipped" );
	asked.build = stock::path_join ( root, "objects" );

	const char* name = os::system_now ( ) == os::system_kind::WINDOWS ? "tone.dll" : "libtone.so";
	bool ready = outside_make ( tools, root );
	bool shipped = ready && ship::ship_make ( asked, tools, made );
	stock::writer said;

	code::problems_write ( made.report, said.add ( ready ? "" : "the library was not built " ).add ( made.problem ).letter ( ' ' ) );

	if ( report.expect ( shipped, said.get ( ) ) ) {

		ship::player_state played;
		int32_t sum = 0;

		report.expect ( os::file_exists ( stock::path_join ( asked.out, stock::text ( name ) ) ), "the library lies in the shipped folder" );
		os::file_remove ( stock::path_join ( stock::path_join ( root, "tone" ), stock::text ( name ) ) );
		os::folder_remove_tree ( asked.build );

		bool opened = ship::player_open ( played, made.game, why );

		if ( report.expect ( opened, opened ? "the shipped game opens" : why.get ( ) ) ) {

			ship::player_ticks ( played, 1, nullptr );
			world::cells_resource ( *played.play.in, world::types_find ( played.play.in->types, "game::total" ), sum );
			report.same ( sum, 42, "the shipped game calls the library it carries" );

		}

		ship::player_close ( played );

	}

	os::folder_remove_tree ( root );

}

void tests::outside_switches_reach_every_build ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "outside_switches_reach_every_build", tools, sdk, root ) )
		return;

	build_write ( root, "game/game.h",
		"#pragma once\n"
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"struct [[lathe::resource]] total { int32_t sum = 0; };\n"
		"#if defined ( CHEATS )\n"
		"struct [[lathe::component]] cheat { int32_t power = 3; };\n"
		"#endif\n"
		"}\n" );
	build_write ( root, "game/game.cpp",
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void add ( total& made ) {\n"
		"\tmade.sum = SYSTEM * 100 + LEVELS;\n"
		"#ifdef CHEATS\n"
		"\tmade.sum += 10 * CHEATS;\n"
		"#endif\n"
		"}\n"
		"}\n" );
	build_write ( root, "game/" OUTSIDE_FILE,
		"lathe libraries 1\n"
		"define \"LEVELS=2\"\n"
		"define ship \"LEVELS=5\"\n"
		"define play \"CHEATS\"\n"
		"define windows \"SYSTEM=1\"\n"
		"define linux \"SYSTEM=2\"\n" );

	const code::build_compiler compilers [ 2 ] = { code::build_compiler::CLANG, code::build_compiler::LATHE };
	int32_t system = os::system_now ( ) == os::system_kind::WINDOWS ? 100 : 200;

	for ( int32_t i = 0; i < 4; i++ ) {

		bool ship = i % 2 == 1;
		const char* name = compilers [ i / 2 ] == code::build_compiler::LATHE ? "Lathe's compiler" : "clang";
		code::build_request asked;
		code::build_request read;
		code::build_result made;
		code::problems none;
		stock::writer said;
		bool cheat = false;

		outside_ask ( root, sdk, compilers [ i / 2 ], asked );
		asked.optimize = ship;
		read = asked;
		report.expect ( code::outside_apply ( read, none ) && !read.libraries && read.defines.count ( ) == ( ship ? 2 : 3 ), "switches alone do not open the system's headers to the module" );

		bool built = code::build_module ( tools, asked, made );

		code::problems_write ( made.report, said );

		if ( !report.expect ( built, stock::writer ( ).add ( name ).add ( " builds a module with switches: " ).add ( said.get ( ), said.size ( ) ).get ( ) ) )
			continue;

		for ( const auto& one : made.reflected.types )
			cheat = cheat || one.register_name.ends ( "cheat" );

		report.expect ( cheat != ship, "a component behind a switch is there only while playing" );
		report.same ( outside_plays ( report, made.library ), system + ( ship ? 5 : 12 ), stock::writer ( ).add ( name ).add ( ship ? " gives a shipped game its own values" : " gives a game being played its own values" ).get ( ) );

	}

	os::folder_remove_tree ( root );

}

void tests::outside_mistakes_name_their_line ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-outside", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	const outside_mistake wrong [ 12 ] = {
		{ "lathe libraries 1\ndefine CHEATS\n", 2, "the line ends with one name in quotes" },
		{ "lathe libraries 1\ndefine\n", 2, "the line ends with one name in quotes" },
		{ "lathe libraries 1\n\ndefine always \"CHEATS\"\n", 3, "between define and the name comes play, ship, windows or linux" },
		{ "lathe libraries 1\ndefine \"LEVEL=high\"\n", 2, "LEVEL=high is not a name" },
		{ "lathe libraries 1\ndefine \"LATHE_MODULE=0\"\n", 2, "LATHE_MODULE=0 is not a name" },
		{ "include \"tone\"\n", 1, "the first line is lathe libraries 1" },
		{ "lathe libraries 9\n", 1, "the first line is lathe libraries 1" },
		{ "lathe libraries 1\nuse \"tone\"\n", 2, "a line starts with include, link, ship or define" },
		{ "lathe libraries 1\n\nlink \"tone.lib\"\n", 3, "after link or ship comes windows or linux" },
		{ "lathe libraries 1\nlink windows\nlink linux\n", 2, "the line ends with one path in quotes" },
		{ "lathe libraries 1\ninclude \"missing\"\n", 2, "there is no folder " },
		{ "lathe libraries 1\nlink windows \"missing\"\nlink linux \"missing\"\n", 0, "there is no file " }
	};

	for ( const outside_mistake& one : wrong ) {

		code::build_request asked;
		code::problems said;

		build_write ( root, "game/" OUTSIDE_FILE, one.words );
		code::build_gather_folder ( stock::path_join ( root, "game" ), asked );

		bool fine = code::outside_apply ( asked, said );

		if ( !report.expect ( !fine && said.items.count ( ) > 0, one.said ) )
			continue;

		report.expect ( said.items [ 0 ].message.starts ( one.said ) && said.items [ 0 ].file.ends ( OUTSIDE_FILE ), said.items [ 0 ].message.get ( ) );

		if ( one.line > 0 )
			report.same ( said.items [ 0 ].line, one.line, "it names the line" );

	}

	code::build_request plain;
	code::problems none;

	os::file_remove ( stock::path_join ( root, "game/" OUTSIDE_FILE ) );
	report.expect ( code::build_gather_folder ( stock::path_join ( root, "game" ), plain ) && plain.outside.empty ( ) && code::outside_apply ( plain, none ) && plain.links.empty ( ), "a module without the file uses nothing from outside" );
	os::folder_remove_tree ( root );

}

void tests::outside_tests ( suite& into ) {

	into.add ( "outside_libraries_link_load_and_run", outside_libraries_link_load_and_run );
	into.add ( "outside_libraries_ship_with_the_game", outside_libraries_ship_with_the_game );
	into.add ( "outside_switches_reach_every_build", outside_switches_reach_every_build );
	into.add ( "outside_mistakes_name_their_line", outside_mistakes_name_their_line );

}