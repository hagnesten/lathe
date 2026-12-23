#include "workshop/versioning/versioning.h"
#include "workshop/editors/editors.h"
#include "os/files/files/files.h"
#include "os/process/environment/environment.h"
#include "os/time/clock/clock.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::versioning_words ( stock::list < stock::text >& out, const char* first, const char* second, const char* third, const char* fourth ) {

	const char* words [ 4 ] = { first, second, third, fourth };

	out.clear ( );

	for ( const char* word : words )
		if ( word )
			out.push ( stock::text ( word ) );

}

bool workshop::versioning_find_git ( stock::text& out ) {

	stock::text devenv;
	stock::text programs;
	const char* names [ 2 ] = { "git.exe", "git" };

	if ( os::environment_search ( names, 2, out ) )
		return true;

	stock::list < stock::text > places;

	if ( os::environment_get ( "ProgramFiles", programs ) )
		places.push ( stock::path_join ( programs, "Git/cmd/git.exe" ) );

	if ( editors_find_studio ( devenv ) )
		places.push ( stock::path_join ( stock::path_parent ( stock::path_normalize ( devenv ) ), "CommonExtensions/Microsoft/TeamFoundation/Team Explorer/Git/cmd/git.exe" ) );

	places.push ( stock::text ( "/usr/bin/git" ) );
	places.push ( stock::text ( "/usr/local/bin/git" ) );

	for ( const stock::text& place : places ) {

		if ( os::file_exists ( place ) ) {

			out = place;

			return true;

		}

	}

	return false;

}

void workshop::versioning_open ( changes_state& state, const stock::text& folder ) {

	if ( state.looked && state.folder == folder )
		return;

	state = changes_state ( );
	state.folder = folder;
	state.looked = true;
	state.found = versioning_find_git ( state.git );

	if ( !state.found ) {

		state.problem = stock::text ( "Git was not found; install Git or put git on the PATH" );

		return;

	}

	stock::list < stock::text > top;

	versioning_words ( top, "rev-parse", "--show-toplevel" );
	versioning_queue ( state, VERSIONING_JOB_TOP, top, "Looking for the repository" );

}

void workshop::versioning_settings ( const changes_state& state, const stock::list < stock::text >& arguments, os::spawn_settings& out ) {

	out = os::spawn_settings ( );
	out.program = state.git;
	out.folder = state.top.empty ( ) ? state.folder : state.top;
	out.environment_mode = os::spawn_environment::ADD;
	out.environment.push ( stock::text ( "GIT_TERMINAL_PROMPT=0" ) );
	out.environment.push ( stock::text ( "GIT_OPTIONAL_LOCKS=0" ) );
	out.arguments.push ( stock::text ( "-c" ) );
	out.arguments.push ( stock::text ( "core.quotepath=false" ) );
	out.arguments.push ( stock::text ( "-c" ) );
	out.arguments.push ( stock::text ( "color.ui=false" ) );

	for ( const stock::text& one : arguments )
		out.arguments.push ( one );

}

workshop::git_end workshop::versioning_ask ( const changes_state& state, const stock::list < stock::text >& arguments, stock::text& said, stock::text& why, int64_t wait, int32_t* code ) {

	os::process run;
	os::spawn_settings settings;

	said = stock::text ( );
	why = stock::text ( );

	if ( state.git.empty ( ) ) {

		why = stock::text ( "Git was not found" );

		return git_end::UNSTARTED;

	}

	versioning_settings ( state, arguments, settings );

	if ( !run.start ( settings ) ) {

		why = stock::writer ( ).add ( "cannot start " ).add ( state.git ).take ( );

		return git_end::UNSTARTED;

	}

	if ( !run.wait ( wait ) ) {

		run.kill ( );
		why = stock::writer ( ).add ( "Git gave no answer to " ).add ( arguments.empty ( ) ? "" : arguments [ 0 ].get ( ) ).add ( " within " ).number ( wait / 1000000000 ).add ( " seconds" ).take ( );

		return git_end::LATE;

	}

	said = run.output_text ( );
	why = run.error_text ( );

	if ( code )
		*code = run.exit_code ( );

	if ( run.exit_code ( ) == 0 )
		return git_end::FINE;

	if ( why.empty ( ) )
		why = stock::writer ( ).add ( "Git ended with code " ).number ( run.exit_code ( ) ).take ( );

	return git_end::REFUSED;

}

bool workshop::versioning_run ( const changes_state& state, const stock::list < stock::text >& arguments, stock::text& said, stock::text& why, int64_t wait ) {

	return versioning_ask ( state, arguments, said, why, wait ) == git_end::FINE;

}

void workshop::versioning_queue ( changes_state& state, int32_t kind, const stock::list < stock::text >& arguments, const char* doing ) {

	change_step step;

	step.kind = kind;
	step.arguments = arguments;
	step.doing = stock::text ( doing ? doing : "" );
	state.queue.push ( step );

}

void workshop::versioning_refresh ( changes_state& state ) {

	stock::list < stock::text > status;

	if ( !state.found || !state.repository )
		return;

	for ( const change_step& one : state.queue )
		if ( one.kind == VERSIONING_JOB_STATUS )
			return;

	status.push ( stock::text ( "status" ) );
	status.push ( stock::text ( "--porcelain=v1" ) );
	status.push ( stock::text ( "--branch" ) );
	status.push ( stock::text ( "-z" ) );
	status.push ( stock::text ( "--untracked-files=all" ) );
	versioning_queue ( state, VERSIONING_JOB_STATUS, status, "" );
	state.checked = os::clock_now ( );

}

void workshop::versioning_show_diff ( changes_state& state, const stock::text& path, bool staged ) {

	stock::list < stock::text > arguments;

	state.picked = path;
	state.picked_staged = staged;
	state.diff.clear ( );

	for ( const change_file& one : state.files ) {

		if ( !( one.path == path ) || staged || one.worked != '?' )
			continue;

		stock::list < uint8_t > bytes;
		stock::text whole = stock::path_join ( state.top, path );

		if ( os::file_load ( whole, bytes ) != os::file_error::NONE )
			return;

		stock::text letters ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );
		int32_t from = 0;

		state.diff.push ( stock::writer ( ).add ( "new file " ).add ( path ).take ( ) );

		for ( int32_t at = 0; at <= letters.size ( ) && state.diff.count ( ) < VERSIONING_DIFF_MOST; at++ ) {

			if ( at < letters.size ( ) && letters [ at ] != '\n' )
				continue;

			int32_t end = at > from && letters [ at - 1 ] == '\r' ? at - 1 : at;

			if ( at < letters.size ( ) || end > from )
				state.diff.push ( stock::writer ( ).letter ( '+' ).add ( letters.part ( from, end - from ) ).take ( ) );

			from = at + 1;

		}

		return;

	}

	arguments.push ( stock::text ( "diff" ) );

	if ( staged )
		arguments.push ( stock::text ( "--cached" ) );

	arguments.push ( stock::text ( "--" ) );
	arguments.push ( path );
	versioning_queue ( state, VERSIONING_JOB_DIFF, arguments, "" );

}

bool workshop::versioning_poll ( changes_state& state ) {

	if ( state.job_kind != VERSIONING_JOB_NONE ) {

		if ( !state.job.wait ( 0 ) )
			return true;

		int32_t kind = state.job_kind;
		bool fine = state.job.exit_code ( ) == 0;
		stock::text said = state.job.output_text ( );
		stock::text error = state.job.error_text ( );

		state.job.close ( );
		state.job_kind = VERSIONING_JOB_NONE;
		state.doing = stock::text ( );
		versioning_finish ( state, kind, fine, said, error );

	}

	if ( state.queue.empty ( ) )
		return false;

	change_step step = state.queue [ 0 ];
	os::spawn_settings settings;

	state.queue.remove ( 0 );
	versioning_settings ( state, step.arguments, settings );

	if ( !state.job.start ( settings ) ) {

		state.problem = stock::writer ( ).add ( "cannot start " ).add ( state.git ).take ( );
		state.queue.clear ( );

		return false;

	}

	state.job_kind = step.kind;
	state.doing = step.doing;

	return true;

}

void workshop::versioning_finish ( changes_state& state, int32_t kind, bool fine, const stock::text& said, const stock::text& error ) {

	stock::text trimmed = error;

	while ( !trimmed.empty ( ) && ( trimmed [ trimmed.size ( ) - 1 ] == '\n' || trimmed [ trimmed.size ( ) - 1 ] == '\r' ) )
		trimmed = trimmed.part ( 0, trimmed.size ( ) - 1 );

	if ( kind == VERSIONING_JOB_TOP ) {

		state.repository = fine;

		if ( fine ) {

			int32_t end = said.size ( );

			while ( end > 0 && ( said [ end - 1 ] == '\n' || said [ end - 1 ] == '\r' ) )
				end--;

			state.top = said.part ( 0, end );
			state.problem = stock::text ( );
			versioning_refresh ( state );

		}

		return;

	}

	if ( kind == VERSIONING_JOB_STATUS ) {

		if ( fine )
			versioning_parse_status ( said, state );
		else
			state.problem = trimmed;

		state.serial++;

		return;

	}

	if ( kind == VERSIONING_JOB_DIFF ) {

		versioning_parse_diff ( said, state.diff );

		return;

	}

	if ( !fine ) {

		state.problem = trimmed.empty ( ) ? stock::text ( "Git refused" ) : trimmed;
		state.queue.clear ( );
		versioning_refresh ( state );

		return;

	}

	state.problem = stock::text ( );

	stock::text first = said.empty ( ) ? trimmed : said;
	int32_t end = 0;

	while ( end < first.size ( ) && first [ end ] != '\n' )
		end++;

	state.said = first.part ( 0, end );

	bool more = false;

	for ( const change_step& one : state.queue )
		more = more || one.kind == VERSIONING_JOB_COMMAND;

	if ( !more )
		versioning_refresh ( state );

}

void workshop::versioning_parse_branch ( const stock::text& header, changes_state& into ) {

	stock::text rest = header.starts ( "## " ) ? header.part ( 3, header.size ( ) - 3 ) : header;

	into.branch = stock::text ( );
	into.upstream = stock::text ( );
	into.ahead = 0;
	into.behind = 0;
	into.born = true;

	if ( rest.starts ( "No commits yet on " ) || rest.starts ( "Initial commit on " ) ) {

		into.branch = rest.part ( 18, rest.size ( ) - 18 );
		into.born = false;

		return;

	}

	int32_t open = rest.find ( " [" );
	stock::text names = open >= 0 ? rest.part ( 0, open ) : rest;
	int32_t dots = names.find ( "..." );

	into.branch = dots >= 0 ? names.part ( 0, dots ) : names;
	into.upstream = dots >= 0 ? names.part ( dots + 3, names.size ( ) - dots - 3 ) : stock::text ( );

	if ( open < 0 )
		return;

	stock::text counts = rest.part ( open + 2, rest.size ( ) - open - 2 );
	const char* labels [ 2 ] = { "ahead ", "behind " };

	for ( int32_t i = 0; i < 2; i++ ) {

		int32_t at = counts.find ( labels [ i ] );

		if ( at < 0 )
			continue;

		int32_t from = at + stock::length ( labels [ i ] );
		int32_t to = from;

		while ( to < counts.size ( ) && counts [ to ] >= '0' && counts [ to ] <= '9' )
			to++;

		int64_t number = 0;

		stock::scan_number ( counts.get ( ) + from, to - from, number );

		if ( i == 0 )
			into.ahead = static_cast < int32_t > ( number );
		else
			into.behind = static_cast < int32_t > ( number );

	}

}

bool workshop::versioning_parse_status ( const stock::text& said, changes_state& into ) {

	stock::list < stock::text > records;
	int32_t from = 0;

	into.files.clear ( );

	for ( int32_t at = 0; at < said.size ( ); at++ ) {

		if ( said [ at ] != '\0' )
			continue;

		records.push ( said.part ( from, at - from ) );
		from = at + 1;

	}

	if ( from < said.size ( ) )
		records.push ( said.part ( from, said.size ( ) - from ) );

	for ( int32_t i = 0; i < records.count ( ); i++ ) {

		const stock::text& one = records [ i ];

		if ( one.starts ( "## " ) ) {

			versioning_parse_branch ( one, into );

			continue;

		}

		if ( one.size ( ) < 4 || one [ 2 ] != ' ' )
			continue;

		change_file made;

		made.staged = one [ 0 ];
		made.worked = one [ 1 ];
		made.path = one.part ( 3, one.size ( ) - 3 );

		if ( ( made.staged == 'R' || made.staged == 'C' ) && i + 1 < records.count ( ) )
			made.from = records [ ++i ];

		into.files.push ( made );

	}

	if ( into.picked.empty ( ) )
		return true;

	bool still = false;

	for ( const change_file& one : into.files )
		still = still || ( one.path == into.picked && ( into.picked_staged ? versioning_staged ( one ) : versioning_worked ( one ) ) );

	if ( !still ) {

		into.picked = stock::text ( );
		into.diff.clear ( );

	}

	return true;

}

void workshop::versioning_parse_diff ( const stock::text& said, stock::list < stock::text >& out ) {

	int32_t from = 0;
	bool body = false;

	out.clear ( );

	for ( int32_t at = 0; at <= said.size ( ) && out.count ( ) < VERSIONING_DIFF_MOST; at++ ) {

		if ( at < said.size ( ) && said [ at ] != '\n' )
			continue;

		int32_t end = at > from && said [ at - 1 ] == '\r' ? at - 1 : at;
		stock::text line = said.part ( from, end - from );

		from = at + 1;

		if ( line.starts ( "@@" ) )
			body = true;

		if ( !body && !line.starts ( "Binary files" ) )
			continue;

		if ( at >= said.size ( ) && line.empty ( ) )
			continue;

		out.push ( line );

	}

}

bool workshop::versioning_staged ( const change_file& one ) {

	return one.staged != ' ' && one.staged != '?' && one.staged != '!';

}

bool workshop::versioning_worked ( const change_file& one ) {

	return one.worked != ' ' && one.worked != '!';

}

int32_t workshop::versioning_count ( const changes_state& state, bool staged ) {

	int32_t count = 0;

	for ( const change_file& one : state.files )
		count += ( staged ? versioning_staged ( one ) : versioning_worked ( one ) ) ? 1 : 0;

	return count;

}

char workshop::versioning_mark ( const change_file& one, bool staged ) {

	char letter = staged ? one.staged : one.worked;

	return letter == '?' ? 'A' : letter;

}