#include "code/build/checking/checking.h"
#include "code/build/diagnostics/diagnostics.h"
#include "code/build/outside/outside.h"
#include "os/time/clock/clock.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void code::checking_arguments ( const build_request& asked, const stock::text& path, stock::list < stock::text >& out ) {

	build_request whole = asked;
	build_unit unit;
	problems said;
	stock::list < stock::text > all;

	unit.source = path;
	outside_apply ( whole, said );
	build_compile_arguments ( whole, unit, all );
	out.clear ( );

	for ( const stock::text& one : all ) {

		if ( one == "-MD" )
			break;

		if ( one == "-g" || one == "-gcodeview" )
			continue;

		out.push ( one );

	}

	out.push ( stock::text ( "-fsyntax-only" ) );
	out.push ( stock::text ( "-Wno-pragma-once-outside-header" ) );
	out.push ( stock::text ( "-I" ) );
	out.push ( stock::path_normalize ( stock::path_parent ( path ) ) );
	out.push ( stock::text ( "-x" ) );
	out.push ( stock::text ( "c++" ) );
	out.push ( stock::text ( "-" ) );

}

bool code::checking_start ( check_job& job, const stock::text& clang, const build_request& asked, const stock::text& path, const stock::text& letters, int32_t version ) {

	os::spawn_settings settings;

	job.run.close ( );
	job.running = false;

	if ( clang.empty ( ) || path.empty ( ) )
		return false;

	settings.program = clang;
	settings.folder = stock::path_parent ( path );
	settings.input = letters;
	checking_arguments ( asked, path, settings.arguments );

	if ( !job.run.start ( settings ) )
		return false;

	job.path = path;
	job.version = version;
	job.running = true;
	job.began = os::clock_now ( );

	return true;

}

bool code::checking_poll ( check_job& job, problems& out ) {

	if ( !job.running )
		return false;

	if ( !job.run.wait ( 0 ) ) {

		if ( os::clock_now ( ) - job.began > CHECKING_WAIT ) {

			job.run.kill ( );
			job.run.close ( );
			job.running = false;

		}

		return false;

	}

	stock::text said ( stock::writer ( ).add ( job.run.error_text ( ) ).add ( job.run.output_text ( ) ).get ( ) );

	job.run.close ( );
	job.running = false;
	checking_read ( said, job.path, out );

	return true;

}

void code::checking_read ( const stock::text& said, const stock::text& path, problems& out ) {

	stock::writer mapped;
	stock::text marker ( CHECKING_STDIN );
	problems all;
	int32_t from = 0;

	out = problems ( );

	for ( int32_t at = said.find ( CHECKING_STDIN ); at >= 0; at = said.find ( CHECKING_STDIN, from ) ) {

		mapped.add ( said.part ( from, at - from ) ).add ( path );
		from = at + marker.size ( );

	}

	mapped.add ( said.part ( from, said.size ( ) - from ) );
	diagnostics_read ( mapped.get ( ), mapped.size ( ), all );

	stock::text wanted = stock::path_normalize ( path );

	for ( const problem& one : all.items )
		if ( stock::path_normalize ( one.file ) == wanted )
			out.add ( one.level, one.file.get ( ), one.line, one.column, one.message.get ( ) );

}

bool code::checking_run ( const stock::text& clang, const build_request& asked, const stock::text& path, const stock::text& letters, problems& out ) {

	check_job job;

	if ( !checking_start ( job, clang, asked, path, letters, 0 ) )
		return false;

	if ( !job.run.wait ( CHECKING_WAIT ) )
		return false;

	return checking_poll ( job, out );

}