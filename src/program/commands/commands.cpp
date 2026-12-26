#include "program/commands/commands.h"
#include "program/proving/proving.h"
#include "program/modding/modding.h"
#include "program/version/version.h"
#include "program/measure/measure.h"
#include "program/triangle/triangle.h"
#include "program/shading/shading.h"
#include "program/capture/capture.h"
#include "program/reflecting/reflecting.h"
#include "program/building/building.h"
#include "program/compiling/compiling.h"
#include "program/doing/doing.h"
#include "program/hailing/hailing.h"
#include "program/serving/serving.h"
#include "program/dedicated/dedicated.h"
#include "program/relaying/relaying.h"
#include "program/editing/editing.h"
#include "program/filming/filming.h"
#include "program/shipping/shipping.h"
#include "program/running/running.h"
#include "program/creating/creating.h"
#include "program/describing/describing.h"
#include "program/caching/caching.h"
#include "program/reusing/reusing.h"
#include "program/trying/trying.h"
#include "code/build/tools/tools.h"
#include "code/build/driver/driver.h"
#include "code/build/bringing/bringing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "stock/numbers/parsing/parsing.h"
#include "os/process/console/console.h"
#include "os/process/subsystem/subsystem.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "ship/stamping/stamping.h"
#include "workshop/emblem/emblem.h"

#ifdef LATHE_TESTS
#include "tests/runner/runner.h"
#include "tests/spawn_tests/spawn_tests.h"
#include "tests/second_program/second_program.h"
#endif

const char* program::option_value ( const stock::list < stock::text >& arguments, const char* name ) {

	for ( int32_t i = 1; i + 1 < arguments.count ( ); i++ )
		if ( arguments [ i ] == name )
			return arguments [ i + 1 ].get ( );

	return nullptr;

}

int32_t program::option_number ( const stock::list < stock::text >& arguments, const char* name, int32_t fallback ) {

	const char* given = option_value ( arguments, name );
	uint32_t value = 0;

	if ( !given )
		return fallback;

	stock::scanned read = stock::scan_natural ( given, stock::length ( given ), value );

	return read.fine && read.used == stock::length ( given ) && value <= 0x7FFFFFFFu ? static_cast < int32_t > ( value ) : fallback;

}

bool program::option_given ( const stock::list < stock::text >& arguments, const char* name ) {

	for ( int32_t i = 1; i < arguments.count ( ); i++ )
		if ( arguments [ i ] == name )
			return true;

	return false;

}

int32_t program::run ( const stock::list < stock::text >& arguments ) {

	if ( reusing_asked ( ) )
		return reusing_run ( arguments );

#ifdef LATHE_TESTS
	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "--spawn-test" )
		return tests::spawn_helper ( arguments );

	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "--second-program" )
		return tests::second_program ( arguments );
#endif

	stock::text beside = running_beside ( );

	if ( !beside.empty ( ) )
		return running_run ( beside, arguments );

	if ( arguments.count ( ) <= 1 ) {

		stock::list < stock::text > opening = arguments;

		opening.push ( stock::text ( "--editor" ) );

		return editing_run ( opening );

	}

	if ( option_value ( arguments, "--console-copy" ) )
		return console_copy ( stock::text ( option_value ( arguments, "--console-copy" ) ) );

	if ( option_value ( arguments, "--window-copy" ) )
		return window_copy ( stock::text ( option_value ( arguments, "--window-copy" ) ) );

	if ( option_value ( arguments, "--stamp-icon" ) )
		return stamp_run ( stock::text ( option_value ( arguments, "--stamp-icon" ) ) );

	if ( option_value ( arguments, "--whole-copy" ) )
		return whole_copy ( stock::text ( option_value ( arguments, "--whole-copy" ) ) );

	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "ship" )
		return shipping_run ( arguments );

	if ( option_value ( arguments, "--run" ) )
		return running_run ( stock::text ( option_value ( arguments, "--run" ) ), arguments );

	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "new" )
		return creating_run ( arguments );

	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "reference" )
		return describing_run ( arguments );

	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "doctor" )
		return code::doctor_run ( option_value ( arguments, "--llvm" ) );

	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "shade" )
		return shading_run ( arguments );

	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "reflect" )
		return reflecting_run ( arguments );

	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "build" )
		return building_run ( arguments );

	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "cc" )
		return compiling_run ( arguments );

	if ( arguments.count ( ) > 2 && arguments [ 1 ] == "do" && arguments [ 2 ] == "--open" )
		return hailing_run ( arguments );

	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "link" )
		return hailing_link ( arguments );

	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "do" )
		return doing_run ( arguments );

	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "try" )
		return proving_run ( arguments );

	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "mod" )
		return modding_run ( arguments );

	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "tools" )
		return doing_tools ( );

	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "test" )
		return trying_run ( arguments );

	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "serve" )
		return dedicated_run ( arguments );

	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "relay" )
		return relaying_run ( arguments );
	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "film" )
		return filming_run ( arguments );

	if ( arguments.count ( ) > 1 && arguments [ 1 ] == "cache" )
		return caching_run ( arguments );

	if ( option_given ( arguments, "--mcp" ) )
		return serving_run ( arguments );

	if ( option_given ( arguments, "--editor" ) )
		return editing_run ( arguments );

	if ( option_given ( arguments, "--self-test" ) ) {

#ifdef LATHE_TESTS
		return tests::run_all ( option_value ( arguments, "--only" ) );
#else
		stock::writer refused;

		refused.add ( "this build holds no self-tests\n" );
		os::console_write ( refused.get ( ), refused.size ( ) );

		return 1;
#endif

	}

	if ( option_given ( arguments, "--measure" ) )
		return measure ( option_value ( arguments, "--measure" ) );

	if ( option_given ( arguments, "--triangle" ) )
		return triangle_run ( option_number ( arguments, "--frames", 0 ) );

	if ( option_given ( arguments, "--triangle-shaders" ) )
		return triangle_save_shaders ( option_value ( arguments, "--triangle-shaders" ) );

	if ( option_given ( arguments, "--capture" ) )
		return capture_run ( arguments );

	stock::writer out;

	out.add ( "Lathe " LATHE_VERSION "\n" );

	if ( !option_given ( arguments, "--version" ) )
		out.add ( "\nusage:\n  lathe                              open the editor\n  lathe --measure [jobs]             time the job system\n  lathe new <folder> <name> [starter] make a project; starters are first_person, third_person, driving, platformer and top_down\n  lathe new <kind> <name> [game]     add code to a game; kinds are component, behavior, system, resource, event, module and match\n  lathe reference [--out file.md]    check that every SDK name is described and write the reference page\n  lathe doctor [--llvm folder]       check the tools that build game code\n  lathe shade <file> --entry <name>  compile a shader [--out file.spv]\n  lathe reflect <module> <files...>  check game code and write its registration [--out file.cpp]\n  lathe build <module> <files...>    build game code into a module [--out folder] [--release] [--compiler lathe|clang]\n  lathe cc <files...> [-o file]      compile and link C++ with Lathe's own compiler [-c] [-O2] [--dll]\n  lathe do <scene> <action> [a=b]    run an editor action on a scene file [--module folder]\n  lathe do --open <action> [a=b]     run it in the editor that is open [--project file]\n  lathe link <lathe:link>            open a link in the editor that is open; --register makes this computer open them with Lathe\n  lathe test --project <file>        run the tests in the game's code [--only name] [--report file.xml]\n  lathe try [trial] --project <file> play the game's trials and say which fail [--out results.xml]\n  lathe mod <folder> --title <text>  make a mod for a shipped game from a folder of files [--game name] [--author name] [--version text] [--about text] [--out file.billet]\n  lathe tools                        list every action as an MCP tool\n  lathe --mcp [--scene file]         serve every action over MCP on standard input and output [--join invitation]\n  lathe serve --project <file>       run the game as a dedicated server with no window [--port n] [--public] [--clients n] [--password word] [--host-password word] [--identity file] [--feed port] [--record file] [--repeat file] [--log file] [--share] [--list name] [--details text] [--matches kind] [--relay address] [--ticks n]\n  lathe relay                        lead players to shared games by a code [--port n] [--public] [--games n] [--guests n] [--rate kilobytes] [--seconds n]\n  lathe --editor [--project file]    open the editor [--scene file] [--module folder] [--actions file] [--light] [--shot file.png --size WxH]\n  lathe ship --project <file>        ship a game as a folder that runs on its own [--out folder] [--since folder] [--server]\n  lathe ship <name> --scene <file>   the same without a project --module folder [--actions file] [--window WxH]\n  lathe cache --folder <folder>      share what imports make with other PCs [--port n] [--public] [--room GB] [--word word]\n  lathe film <from> [to.film]        make a film from another film, a GIF or numbered pictures [--sound file] [--quality 80] [--size WxH] [--rate n] [--sharp] [--tiled] [--silent]\n  lathe --run <file.game>            run a shipped game [--check ticks] [--log file] [--page port] [--rate n] [--public]\n  lathe --triangle                   draw a turning triangle in a window\n  lathe --capture <file.png>         draw a frame without a window [--size WxH] [--reference]\n  lathe --version                    print the version\n\nlathe.exe is the windowed program and lathe.com the same program for terminals.\n" );

	os::console_write ( out.get ( ), out.size ( ) );

	return 0;

}

int32_t program::console_copy ( const stock::text& to ) {

	stock::text self;
	stock::text why;
	stock::writer said;

	if ( os::program_path ( self ) != os::file_error::NONE || os::file_copy ( self, to, true ) != os::file_error::NONE ) {

		said.add ( "cannot copy the program to " ).add ( to ).letter ( '\n' );
		os::console_error ( said.get ( ), said.size ( ) );

		return 1;

	}

	if ( !code::bringing_drop ( to ) || !os::subsystem_set ( to, false, why ) || !stamp_icon ( to, why ) || !carry_sdk ( to, why ) ) {

		said.add ( why ).letter ( '\n' );
		os::console_error ( said.get ( ), said.size ( ) );

		return 1;

	}

	return 0;

}

int32_t program::window_copy ( const stock::text& to ) {

	stock::text self;
	stock::text why ( "cannot copy the program" );

	if ( os::program_path ( self ) == os::file_error::NONE && os::file_copy ( self, to, true ) == os::file_error::NONE && os::subsystem_set ( to, true, why ) )
		return 0;

	stock::writer said;

	said.add ( why ).letter ( '\n' );
	os::console_error ( said.get ( ), said.size ( ) );

	return 1;

}

bool program::stamp_icon ( const stock::text& path, stock::text& why ) {

	const int32_t sizes [ COMMANDS_ICON_SIZES ] = { 16, 24, 32, 48, 64, 256 };
	stock::list < ship::stamp_image > images;

	for ( int32_t i = 0; i < COMMANDS_ICON_SIZES; i++ ) {

		ship::stamp_image one;

		one.size = sizes [ i ];
		workshop::emblem_pixels ( sizes [ i ], one.pixels );
		images.push ( stock::move ( one ) );

	}

	return ship::stamping_file_icon ( path, images, why );

}

bool program::carry_sdk ( const stock::text& path, stock::text& why ) {

	stock::text sdk;

	if ( code::build_sdk_folder ( sdk ) && code::bringing_add ( path, stock::path_parent ( sdk ) ) )
		return true;

	why = stock::writer ( ).add ( "cannot put the SDK into " ).add ( path ).take ( );

	return false;

}

int32_t program::whole_copy ( const stock::text& to ) {

	stock::text self;
	stock::text why ( "cannot copy the program" );

	if ( os::program_path ( self ) == os::file_error::NONE && os::file_copy ( self, to, true ) == os::file_error::NONE && carry_sdk ( to, why ) )
		return 0;

	stock::writer said;

	said.add ( why ).letter ( '\n' );
	os::console_error ( said.get ( ), said.size ( ) );

	return 1;

}

int32_t program::stamp_run ( const stock::text& path ) {

	stock::text why ( "cannot change the program" );

	if ( code::bringing_drop ( path ) && stamp_icon ( path, why ) && carry_sdk ( path, why ) )
		return 0;

	stock::writer said;

	said.add ( why ).letter ( '\n' );
	os::console_error ( said.get ( ), said.size ( ) );

	return 1;

}