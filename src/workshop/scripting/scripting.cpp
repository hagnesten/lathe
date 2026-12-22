#include "workshop/scripting/scripting.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::scripting_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "script_run",
			.title = "Run script",
			.description = "Runs a file of actions, one to a line, and stops at the first that is refused. A line may keep its answer under a name, as in crate = entity_create, for later lines to use as $crate. Scene edits next to each other are one undo step.",
			.menu = "Game/Run script file",
			.keywords = "script steps batch automate file commands actions",
			.journaled = false,
			.run = scripting_run,
			.arguments = { { .name = "path", .tip = "The script file, in full or named from the project's folder", .required = true } }
		},
		{
			.name = "script_pick",
			.title = "Run script",
			.description = "Opens the file dialog to pick a script file and runs it.",
			.menu = "Game/Run script",
			.keywords = "script steps browse dialog open automate",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = scripting_pick
		}
	};

	actions_rows ( registry, rows );

}
bool workshop::scripting_split ( const stock::text& line, stock::text& keeps, stock::text& command ) {

	int32_t size = line.size ( );
	int32_t from = 0;

	keeps = stock::text ( );

	while ( size > 0 && ( line [ size - 1 ] == ' ' || line [ size - 1 ] == '\t' || line [ size - 1 ] == '\r' ) )
		size--;

	while ( from < size && ( line [ from ] == ' ' || line [ from ] == '\t' ) )
		from++;

	if ( from == size || line [ from ] == '#' )
		return false;

	int32_t end = from;

	while ( end < size && line [ end ] != ' ' && line [ end ] != '\t' )
		end++;

	int32_t after = end;

	while ( after < size && ( line [ after ] == ' ' || line [ after ] == '\t' ) )
		after++;

	if ( after < size && line [ after ] == '=' ) {

		keeps = line.part ( from, end - from );
		from = after + 1;

	}

	command = line.part ( from, size - from );

	return true;

}

bool workshop::scripting_read ( const char* letters, int32_t size, stock::list < script_line >& out, stock::text& why ) {

	int32_t from = 0;
	int32_t number = 0;

	out.clear ( );

	for ( int32_t at = 0; at <= size; at++ ) {

		if ( at < size && letters [ at ] != '\n' )
			continue;

		script_line one;
		stock::text command;
		stock::text line ( letters + from, at - from );

		from = at + 1;
		number++;

		if ( !scripting_split ( line, one.keeps, command ) )
			continue;

		one.number = number;

		if ( !one.keeps.empty ( ) && !actions_name_fine ( one.keeps.get ( ) ) ) {

			why = scripting_said ( number, stock::text ( ), stock::text ( "a kept name is lowercase letters, digits and underscores" ) );

			return false;

		}

		if ( !actions_parse ( command.get ( ), one.action, one.given, why ) ) {

			why = scripting_said ( number, stock::text ( ), why );

			return false;

		}

		out.push ( one );

	}

	return true;

}

bool workshop::scripting_known ( const action_registry& registry, const stock::list < script_line >& lines, stock::text& why ) {

	for ( const script_line& one : lines ) {

		if ( actions_find ( registry, one.action.get ( ) ) )
			continue;

		why = scripting_said ( one.number, stock::text ( ), stock::text ( stock::writer ( ).add ( "there is no action named " ).add ( one.action ).get ( ) ) );

		return false;

	}

	return true;

}

bool workshop::scripting_fill ( const script_names& known, const stock::text& value, stock::text& out, stock::text& why ) {

	stock::writer made;

	for ( int32_t at = 0; at < value.size ( ); at++ ) {

		if ( value [ at ] != '$' ) {

			made.letter ( value [ at ] );

			continue;

		}

		if ( at + 1 < value.size ( ) && value [ at + 1 ] == '$' ) {

			made.letter ( '$' );
			at++;

			continue;

		}

		int32_t end = at + 1;

		while ( end < value.size ( ) && ( ( value [ end ] >= 'a' && value [ end ] <= 'z' ) || ( value [ end ] >= '0' && value [ end ] <= '9' ) || value [ end ] == '_' ) )
			end++;

		stock::text name = value.part ( at + 1, end - at - 1 );
		int32_t found = -1;

		for ( int32_t i = 0; i < known.names.count ( ); i++ )
			if ( known.names [ i ] == name )
				found = i;

		if ( found < 0 ) {

			why = stock::text ( stock::writer ( ).add ( "nothing was kept as $" ).add ( name ).add ( "; write $$ for a dollar sign" ).get ( ) );

			return false;

		}

		made.add ( known.values [ found ] );
		at = end - 1;

	}

	out = stock::text ( made.get ( ), made.size ( ) );

	return true;

}

void workshop::scripting_keep ( script_names& known, const stock::text& name, const stock::text& value ) {

	for ( int32_t i = 0; i < known.names.count ( ); i++ ) {

		if ( known.names [ i ] == name ) {

			known.values [ i ] = value;

			return;

		}

	}

	known.names.push ( name );
	known.values.push ( value );

}

stock::text workshop::scripting_said ( int32_t line, const stock::text& action, const stock::text& message ) {

	stock::writer said;

	said.add ( "line " ).number ( line ).add ( ": " );

	if ( !action.empty ( ) )
		said.add ( action ).add ( ": " );

	said.add ( message );

	return stock::text ( said.get ( ), said.size ( ) );

}

stock::text workshop::scripting_path ( const action_context& at, const char* path ) {

	stock::text named ( path ? path : "" );

	return at.game ? project_path ( *at.game, named ) : named;

}

bool workshop::scripting_lines ( action_context& at, const stock::list < script_line >& lines, const char* title, action_result& out ) {

	script_names known;
	stock::writer answers;
	bool own = !at.doc || !at.doc->open;

	for ( const script_line& one : lines ) {

		const action_definition* found = actions_find ( *at.registry, one.action.get ( ) );
		action_values filled = one.given;
		action_result done;
		bool ready = true;

		for ( int32_t i = 0; ready && i < filled.values.count ( ); i++ )
			ready = scripting_fill ( known, one.given.values [ i ], filled.values [ i ], done.message );

		if ( own && at.doc && found && !found->journaled && at.doc->open )
			journal_end ( *at.doc );

		if ( own && at.doc && found && found->journaled && !at.doc->open )
			journal_begin ( *at.doc, title, at.actor.get ( ) );

		if ( ready )
			done = actions_run ( *at.registry, at, one.action.get ( ), filled );

		if ( !done.fine ) {

			if ( own && at.doc && at.doc->open )
				journal_cancel ( *at.doc );

			out.message = scripting_said ( one.number, one.action, done.message );
			out.value = stock::text ( answers.get ( ), answers.size ( ) );

			return false;

		}

		if ( !one.keeps.empty ( ) )
			scripting_keep ( known, one.keeps, done.value );

		answers.add ( scripting_said ( one.number, one.action, done.message ) ).letter ( '\n' );

	}

	if ( own && at.doc && at.doc->open )
		journal_end ( *at.doc );

	out.value = stock::text ( answers.get ( ), answers.size ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "ran " ).number ( lines.count ( ) ).add ( lines.count ( ) == 1 ? " action" : " actions" ).get ( ) );

	return true;

}

bool workshop::scripting_run ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path = scripting_path ( at, given.get ( "path" ) );
	stock::list < uint8_t > bytes;
	stock::list < script_line > lines;

	if ( !at.registry ) {

		out.message = stock::text ( "there are no actions to run a script with here" );

		return false;

	}

	if ( at.scripts >= SCRIPTING_DEEPEST ) {

		out.message = stock::text ( "scripts are running each other too deep; does one run itself?" );

		return false;

	}

	if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

		out.message = stock::text ( stock::writer ( ).add ( "cannot read " ).add ( path ).get ( ) );

		return false;

	}

	if ( !scripting_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), lines, out.message ) || !scripting_known ( *at.registry, lines, out.message ) )
		return false;

	stock::text title ( stock::writer ( ).add ( "Run " ).add ( stock::path_name ( path ) ).get ( ) );

	at.scripts++;

	bool fine = scripting_lines ( at, lines, title.get ( ), out );

	at.scripts--;

	return fine;

}

bool workshop::scripting_pick ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.script_asked ) {

		out.message = stock::text ( "there is no window to open the file dialog from" );

		return false;

	}

	*at.script_asked = true;
	out.message = stock::text ( "picking a script to run" );

	return true;

}