#include "tests/thread_variable_tests/thread_variable_tests.h"
#include "tests/conformance_tests/conformance_tests.h"
#include "tests/files_tests/files_tests.h"
#include "code/build/tools/tools.h"
#include "code/compile/command/command.h"
#include "os/files/files/files.h"
#include "os/process/spawn/spawn.h"

stock::text tests::thread_variables_source ( int32_t first, const char* use ) {

	const char* lines [ THREAD_VARIABLE_ORDERS ] = {
		"thread_local char one = 1;\n",
		"thread_local int four = 4;\n",
		"alignas ( 16 ) thread_local short sixteen = 16;\n",
		"alignas ( 64 ) thread_local char wide = 64;\n"
	};
	stock::writer made;

	for ( int32_t i = 0; i < THREAD_VARIABLE_ORDERS; i++ )
		made.add ( lines [ ( first + i ) % THREAD_VARIABLE_ORDERS ] );

	made.add ( "int off ( void* at, int align ) { return static_cast < int > ( reinterpret_cast < unsigned long long > ( at ) % align ); }\n" );

	return made.add ( use ).take ( );

}

bool tests::thread_variables_printed ( const stock::text& program, stock::text& out, check& report ) {

	os::process child;
	os::spawn_settings settings;

	settings.program = program;

	if ( !report.expect ( child.start ( settings ) && child.wait ( 30000000000ll ) && child.exit_code ( ) == 0, "the program runs and ends" ) )
		return false;

	out = child.output_text ( );

	return true;

}

bool tests::thread_variables_by_clang ( const stock::text& clang, const stock::text& given, const stock::text& program, check& report ) {

	os::process child;
	os::spawn_settings settings;

	settings.program = clang;
	settings.arguments.push ( given );
	settings.arguments.push ( stock::text ( "-o" ) );
	settings.arguments.push ( program );

	return report.expect ( child.start ( settings ) && child.wait ( 120000000000ll ) && child.exit_code ( ) == 0, child.error_text ( ).get ( ) );

}

void tests::thread_variables_start_right_with_the_c_library ( check& report ) {

	const char* use = R"(
		extern "C" int printf ( const char*, ... );
		void show ( ) { printf ( "%d %d %d %d, %d %d %d;", one, four, sixteen, wide, off ( &four, 4 ), off ( &sixteen, 16 ), off ( &wide, 64 ) ); one++; four++; sixteen++; wide++; }
		#ifdef _WIN32
		extern "C" void* CreateThread ( void*, unsigned long long, unsigned long ( * ) ( void* ), void*, unsigned long, unsigned long* );
		extern "C" unsigned long WaitForSingleObject ( void*, unsigned long );
		unsigned long work ( void* ) { show ( ); return 0; }
		void second ( ) { WaitForSingleObject ( CreateThread ( nullptr, 0, work, nullptr, 0, nullptr ), 0xFFFFFFFF ); }
		#else
		extern "C" int pthread_create ( unsigned long*, const void*, void* ( * ) ( void* ), void* );
		extern "C" int pthread_join ( unsigned long, void** );
		void* work ( void* ) { show ( ); return nullptr; }
		void second ( ) { unsigned long made; if ( pthread_create ( &made, nullptr, work, nullptr ) == 0 ) pthread_join ( made, nullptr ); }
		#endif
		int main ( ) { show ( ); second ( ); show ( ); return 0; }
	)";
	const char* wanted = "1 4 16 64, 0 0 0;1 4 16 64, 0 0 0;2 5 17 65, 0 0 0;";
	bool linux = os::system_now ( ) == os::system_kind::LINUX;
	code::toolset tools;
	stock::text folder;

	if ( !code::tools_find ( code::tool_places_here ( nullptr ), tools ) ) {

		report.skip ( "clang is not installed" );

		return;

	}

	if ( !files_scratch ( report, folder ) )
		return;

	for ( int32_t first = 0; first < THREAD_VARIABLE_ORDERS; first++ ) {

		stock::text source = files_in ( folder, "threads.cpp" );
		stock::text ours = files_in ( folder, "ours.exe" );
		stock::text theirs = files_in ( folder, "theirs.exe" );
		stock::text letters = thread_variables_source ( first, use );
		stock::text said;
		stock::text expected;

		os::file_save ( source, letters.get ( ), letters.size ( ) );

		if ( thread_variables_by_clang ( tools.clang, source, theirs, report ) && thread_variables_printed ( theirs, expected, report ) )
			report.same ( expected.get ( ), wanted, "clang's build" );

		for ( int32_t level = 0; level <= 2; level += 2 ) {

			code::command_options options;
			stock::writer printed;

			options.sources.push ( source );
			options.level = level;
			options.compile_only = linux;
			options.output = linux ? files_in ( folder, "ours.o" ) : ours;

			bool built = report.expect ( code::command_run ( options, printed ) == 0, printed.get ( ) ) && ( !linux || thread_variables_by_clang ( tools.clang, options.output, ours, report ) );

			if ( built && thread_variables_printed ( ours, said, report ) )
				report.same ( said.get ( ), wanted, "[basic.stc.thread] every thread starts with the written values at the asked alignment" );

		}

	}

	files_clean ( report, folder );

}

void tests::thread_variables_start_right_alone ( check& report ) {

	const char* use = R"(
		int right ( ) { return one == 1 && four == 4 && sixteen == 16 && wide == 64 && off ( &four, 4 ) + off ( &sixteen, 16 ) + off ( &wide, 64 ) == 0; }
		int other = 1;
		#ifdef _WIN32
		extern "C" void* CreateThread ( void*, unsigned long long, unsigned long ( * ) ( void* ), void*, unsigned long, unsigned long* );
		extern "C" unsigned long WaitForSingleObject ( void*, unsigned long );
		unsigned long work ( void* ) { other = right ( ); return 0; }
		void second ( ) { other = 0; WaitForSingleObject ( CreateThread ( nullptr, 0, work, nullptr, 0, nullptr ), 0xFFFFFFFF ); }
		#else
		void second ( ) { }
		#endif
		int main ( ) { int first = right ( ); second ( ); return first * 10 + other; }
	)";

	for ( int32_t first = 0; first < THREAD_VARIABLE_ORDERS; first++ ) {

		int32_t exit_code = -1;

		if ( conform_program ( thread_variables_source ( first, use ).get ( ), exit_code, report ) )
			report.same ( exit_code, 11, "[basic.stc.thread] the same holds in a program without the C library" );

	}

}

void tests::thread_variable_tests ( suite& into ) {

	into.add ( "thread_variables_start_right_with_the_c_library", thread_variables_start_right_with_the_c_library );
	into.add ( "thread_variables_start_right_alone", thread_variables_start_right_alone );

}