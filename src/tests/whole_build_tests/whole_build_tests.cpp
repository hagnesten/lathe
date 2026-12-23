#include "tests/whole_build_tests/whole_build_tests.h"
#include "tests/files_tests/files_tests.h"
#include "code/build/driver/driver.h"
#include "code/compile/command/command.h"
#include "code/compile/front/translate/translate.h"
#include "code/compile/link/system/system.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/spawn/spawn.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"

bool tests::whole_build_asked ( check& report ) {

	if ( !report.asked )
		report.skip ( "it takes minutes, so it only runs when --only gives its whole name" );

	return report.asked;

}

bool tests::whole_build_sources ( const stock::text& root, os::system_kind system, stock::writer& out ) {

	stock::list < os::folder_entry > found;

	if ( os::folder_walk ( stock::path_join ( root, "src" ), found ) != os::file_error::NONE )
		return false;

	const char* other = system == os::system_kind::LINUX ? "os/windows/" : "os/linux/";

	for ( const os::folder_entry& one : found )
		if ( !one.folder && one.name.ends ( ".cpp" ) && one.name.find ( other ) != 0 )
			out.letter ( '"' ).add ( root ).add ( "/src/" ).add ( one.name ).add ( "\"\n" );

	return !out.empty ( );

}

bool tests::whole_build_options ( check& report, const stock::text& folder, os::system_kind system, stock::text& out ) {

	stock::text sdk;
	stock::text root;
	stock::writer options;

	if ( code::build_sdk_folder ( sdk ) )
		root = stock::path_parent ( stock::path_parent ( sdk ) );

	while ( !root.empty ( ) && !os::file_exists ( stock::path_join ( root, "lathe.vcxproj" ) ) )
		root = stock::path_parent ( root );

	if ( root.empty ( ) || !whole_build_sources ( root, system, options ) ) {

		report.skip ( "the engine's sources are not beside this program" );

		return false;

	}

	options.add ( "-O2 \"-I" ).add ( root ).add ( "/src\" \"-I" ).add ( root ).add ( "\"\n" );

	if ( system == os::system_kind::WINDOWS )
		options.add ( "--target=x86_64-windows -DUNICODE -D_UNICODE --entry start --windows --stack 8388608\n" )
			.add ( "-lkernel32 -luser32 -lgdi32 -lshell32 -lole32 -ladvapi32 -lws2_32 -limm32 -ldwmapi -lshcore -lhid -lsetupapi -lsynchronization\n" );
	else
		options.add ( "--target=x86_64-linux -D__stdcall=\n" );

	out = files_in ( folder, "engine.txt" );

	return report.expect ( os::file_save ( out, options.get ( ), options.size ( ) ) == os::file_error::NONE, "the options are written" );

}

bool tests::whole_build_here ( check& report, const stock::text& options, const stock::text& output ) {

	stock::list < stock::text > given;
	code::command_options asked;
	stock::writer printed;

	given.push ( stock::writer ( ).letter ( '@' ).add ( options ).take ( ) );
	given.push ( stock::text ( "-o" ) );
	given.push ( output );

	bool fine = code::command_parse ( given, 0, asked, printed ) && code::command_run ( asked, printed ) == 0;

	return report.expect ( fine, printed.empty ( ) ? "the engine is compiled and linked" : printed.get ( ) );

}

bool tests::whole_build_again ( check& report, const stock::text& program, const stock::text& options, const stock::text& output ) {

	os::spawn_settings asked;
	os::process run;

	asked.program = program;
	asked.arguments.push ( stock::text ( "cc" ) );
	asked.arguments.push ( stock::writer ( ).letter ( '@' ).add ( options ).take ( ) );
	asked.arguments.push ( stock::text ( "-o" ) );
	asked.arguments.push ( output );

	return report.expect ( run.start ( asked ) && run.wait ( ), "the engine it made starts and ends" ) && report.same ( run.exit_code ( ), 0, "and compiles and links the engine" );

}

void tests::whole_engine_builds_itself_the_same_twice ( check& report ) {

	stock::text folder;
	stock::text options;

	if ( !whole_build_asked ( report ) || !files_scratch ( report, folder ) )
		return;

	stock::text first = files_in ( folder, "first.exe" );
	stock::text second = files_in ( folder, "second.exe" );
	stock::list < uint8_t > bytes [ 2 ];

	if ( whole_build_options ( report, folder, os::system_now ( ), options ) && whole_build_here ( report, options, first ) && whole_build_again ( report, first, options, second ) ) {

		report.expect ( os::file_load ( first, bytes [ 0 ] ) == os::file_error::NONE && os::file_load ( second, bytes [ 1 ] ) == os::file_error::NONE, "both programs are there" );
		report.expect ( !bytes [ 0 ].empty ( ) && bytes [ 0 ].count ( ) == bytes [ 1 ].count ( ) && stock::bytes_equal ( bytes [ 0 ].data ( ), bytes [ 1 ].data ( ), bytes [ 0 ].count ( ) ), "the engine this program makes and the one that engine makes are the same bytes" );

	}

	files_clean ( report, folder );

}

void tests::whole_engine_builds_for_linux ( check& report ) {

	stock::text folder;
	stock::text options;

	if ( !whole_build_asked ( report ) || !files_scratch ( report, folder ) )
		return;

	stock::text output = files_in ( folder, "lathe" );
	stock::list < uint8_t > bytes;

	if ( whole_build_options ( report, folder, os::system_kind::LINUX, options ) && whole_build_here ( report, options, output ) )
		report.expect ( os::file_load ( output, bytes ) == os::file_error::NONE && bytes.count ( ) > 4 && stock::bytes_equal ( bytes.data ( ), "\x7F" "ELF", 4 ), "the program is an ELF file" );

	files_clean ( report, folder );

}

void tests::system_headers_compile_alone ( check& report ) {

	const char* languages [ 2 ] = { LANGUAGE_CPP_20, LANGUAGE_CPP_26 };
	stock::list < stock::text > folders;
	stock::list < os::folder_entry > found;
	int32_t compiled = 0;

	if ( !whole_build_asked ( report ) )
		return;

	code::system_include_folders ( folders );

	if ( folders.empty ( ) || os::folder_list ( folders [ 0 ], found ) != os::file_error::NONE ) {

		report.skip ( "Visual Studio's C++ library is not on this computer" );

		return;

	}

	for ( const os::folder_entry& one : found ) {

		if ( one.folder || one.name.find ( "." ) >= 0 )
			continue;

		stock::text letters = stock::writer ( ).add ( "#include <" ).add ( one.name ).add ( ">\nint used ( ) { return 1; }\n" ).take ( );

		for ( const char* language : languages ) {

			code::unit_settings settings;
			code::translation* unit = stock::create < code::translation > ( );
			code::problems problems;

			settings.folders = folders;
			settings.language = language;
			settings.system = os::system_kind::WINDOWS;
			settings.exceptions = true;
			settings.defines.push ( stock::text ( "_SILENCE_STDEXT_HASH_DEPRECATION_WARNINGS" ) );

			bool fine = code::translate_text ( "alone.cpp", letters.get ( ), letters.size ( ), settings, *unit, problems ) && problems.errors == 0;

			report.expect ( fine, stock::writer ( ).add ( one.name ).add ( " as " ).add ( language ).get ( ) );
			compiled += fine ? 1 : 0;
			stock::destroy ( unit );

		}

	}

	report.expect ( compiled > 0, "headers are there" );

}

void tests::whole_build_tests ( suite& into ) {

	into.add ( "whole_engine_builds_itself_the_same_twice", whole_engine_builds_itself_the_same_twice );
	into.add ( "whole_engine_builds_for_linux", whole_engine_builds_for_linux );
	into.add ( "system_headers_compile_alone", system_headers_compile_alone );

}