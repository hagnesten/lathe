#include "code/build/analyzing/analyzing.h"
#include "code/build/diagnostics/diagnostics.h"
#include "code/build/outside/outside.h"
#include "code/reflect/gather/gather.h"
#include "os/process/spawn/spawn.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

code::analysis_run::~analysis_run ( ) {

	worker.join ( );

}

bool code::analyzing_prepare ( analysis_run& run, const stock::text& module, stock::text& why ) {

	if ( run.busy ) {

		why = stock::text ( "the code is being analyzed already" );

		return false;

	}

	toolset tools;
	stock::text sdk;

	tools_find ( tool_places_here ( nullptr ), tools );

	if ( tools.clang.empty ( ) ) {

		why = stock::text ( "analyzing code needs clang, which was not found" );

		return false;

	}

	run.asked = build_request ( );

	if ( !build_sdk_folder ( sdk ) || !build_gather_folder ( module, run.asked ) ) {

		why = stock::writer ( ).add ( "there is no code to analyze in " ).add ( module ).take ( );

		return false;

	}

	problems said;

	if ( !outside_apply ( run.asked, said ) ) {

		why = stock::writer ( ).add ( said.items [ 0 ].file ).add ( ":" ).number ( said.items [ 0 ].line ).add ( ": " ).add ( said.items [ 0 ].message ).take ( );

		return false;

	}

	run.clang = tools.clang;
	run.asked.name = stock::text ( "module" );
	run.asked.sdk = sdk;

	return true;

}

bool code::analyzing_start ( analysis_run& run ) {

	if ( run.busy || run.clang.empty ( ) )
		return false;

	os::thread_settings how;

	how.name = "lathe analysis";
	run.worker.join ( );
	run.found.clear ( );
	run.files = 0;
	run.missed = 0;
	run.finished.store ( 0 );
	run.busy = true;

	if ( !run.worker.start ( analyzing_work, &run, how ) )
		analyzing_work ( &run );

	return true;

}

bool code::analyzing_take ( analysis_run& run ) {

	if ( !run.busy || run.finished.load ( ) == 0 )
		return false;

	run.worker.join ( );
	run.busy = false;

	return true;

}

stock::text code::analyzing_said ( const analysis_run& run ) {

	stock::writer said;
	int32_t count = run.found.errors + run.found.warnings;

	said.add ( "Analyzed " ).number ( run.files ).add ( run.files == 1 ? " file: " : " files: " );

	if ( count == 0 )
		said.add ( "nothing found" );
	else
		said.number ( count ).add ( count == 1 ? " problem" : " problems" );

	if ( run.missed > 0 )
		said.add ( ", " ).number ( run.missed ).add ( " could not be read" );

	return said.take ( );

}

void code::analyzing_work ( void* given ) {

	analysis_run& run = *static_cast < analysis_run* > ( given );
	stock::list < stock::text > files;

	for ( const stock::text& source : run.asked.sources )
		if ( !gather_is_header ( source ) )
			files.push ( source );

	for ( int32_t from = 0; from < files.count ( ); from += ANALYZING_AT_ONCE ) {

		os::process jobs [ ANALYZING_AT_ONCE ];
		int32_t count = stock::min ( files.count ( ) - from, ANALYZING_AT_ONCE );

		for ( int32_t i = 0; i < count; i++ ) {

			os::spawn_settings settings;

			settings.program = run.clang;
			settings.folder = stock::path_parent ( files [ from + i ] );
			analyzing_arguments ( run.asked, files [ from + i ], settings.arguments );
			jobs [ i ].start ( settings );

		}

		for ( int32_t i = 0; i < count; i++ ) {

			problems said;

			if ( !jobs [ i ].started ( ) || !jobs [ i ].wait ( ANALYZING_WAIT ) ) {

				jobs [ i ].kill ( );
				run.missed++;

				continue;

			}

			analyzing_read ( stock::writer ( ).add ( jobs [ i ].error_text ( ) ).add ( jobs [ i ].output_text ( ) ).take ( ), said );
			analyzing_join ( said, run.found );
			run.files++;

		}

	}

	run.finished.store ( 1 );

}

void code::analyzing_arguments ( const build_request& asked, const stock::text& path, stock::list < stock::text >& out ) {

	build_unit unit;
	stock::list < stock::text > all;

	unit.source = path;
	build_compile_arguments ( asked, unit, all );
	out.clear ( );

	for ( const stock::text& one : all ) {

		if ( one == "-MD" )
			break;

		if ( one == "-g" || one == "-gcodeview" )
			continue;

		out.push ( one );

	}

	out.push ( stock::text ( "--analyze" ) );
	out.push ( stock::text ( "--analyzer-output" ) );
	out.push ( stock::text ( "text" ) );
	out.push ( path );

}

void code::analyzing_read ( const stock::text& said, problems& out ) {

	problems all;
	stock::text warned;

	diagnostics_read ( said.get ( ), said.size ( ), all );
	out.clear ( );

	for ( const problem& one : all.items ) {

		int32_t mark = one.message.ends ( "]" ) ? one.message.find ( " [" ) : -1;
		stock::text words = mark > 0 ? one.message.part ( 0, mark ) : one.message;

		if ( one.level != problem_level::NOTE )
			warned = words;
		else if ( words == warned || words == "Taking true branch" || words == "Taking false branch" )
			continue;

		out.add ( one.level, one.file.get ( ), one.line, one.column, words.get ( ) );

	}

}

void code::analyzing_join ( const problems& from, problems& into ) {

	bool known = false;

	for ( const problem& one : from.items ) {

		if ( one.level != problem_level::NOTE ) {

			known = false;

			for ( const problem& other : into.items )
				known = known || ( other.level == one.level && other.line == one.line && other.column == one.column && other.file == one.file && other.message == one.message );

		}

		if ( !known )
			into.add ( one.level, one.file.get ( ), one.line, one.column, one.message.get ( ) );

	}

}