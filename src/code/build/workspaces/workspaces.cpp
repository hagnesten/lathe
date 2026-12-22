#include "code/build/workspaces/workspaces.h"
#include "stock/strings/paths/paths.h"

stock::text code::workspaces_path ( const build_request& asked ) {

	return stock::path_join ( asked.folder, stock::text ( stock::writer ( ).add ( stock::path_name ( asked.folder ) ).add ( WORKSPACES_ENDING ).get ( ) ) );

}

stock::text code::workspaces_source_folder ( const build_request& asked ) {

	stock::text shared;

	for ( const stock::text& source : asked.sources ) {

		stock::text folder = stock::path_parent ( stock::path_normalize ( source ) );
		stock::text below;

		if ( shared.empty ( ) )
			shared = folder;

		while ( !shared.empty ( ) && ( !stock::path_relative_to ( folder, shared, below ) || below == ".." || below.starts ( "../" ) ) ) {

			stock::text above = stock::path_parent ( shared );

			shared = above == shared ? stock::text ( ) : above;

		}

	}

	return shared.empty ( ) ? asked.folder : shared;

}

void code::workspaces_words ( const stock::text& line, stock::list < stock::text >& out ) {

	stock::writer word;
	bool quoted = false;
	bool any = false;

	out.clear ( );

	for ( int32_t at = 0; at <= line.size ( ); at++ ) {

		if ( at == line.size ( ) || ( !quoted && line [ at ] == ' ' ) ) {

			if ( any )
				out.push ( stock::text ( word.get ( ), word.size ( ) ) );

			word = stock::writer ( );
			any = false;

			continue;

		}

		any = true;

		if ( line [ at ] == '"' )
			quoted = !quoted;
		else
			word.letter ( line [ at ] );

	}

}

void code::workspaces_pair ( stock::json_writer& to, const char* name, const stock::text& value ) {

	stock::json_key ( to, name );
	stock::json_write_text ( to, value.get ( ), value.size ( ) );

}

void code::workspaces_tasks ( const build_request& asked, const stock::text& lathe, stock::json_writer& to ) {

	stock::json_begin_object ( to );
	workspaces_pair ( to, "version", stock::text ( "2.0.0" ) );
	stock::json_key ( to, "tasks" );
	stock::json_begin_list ( to );
	stock::json_begin_object ( to );
	workspaces_pair ( to, "label", stock::text ( "lathe build" ) );
	workspaces_pair ( to, "type", stock::text ( "process" ) );
	workspaces_pair ( to, "command", lathe );
	stock::json_key ( to, "args" );
	stock::json_begin_list ( to );
	stock::json_write_text ( to, "build" );
	stock::json_write_text ( to, asked.name.get ( ) );

	for ( const stock::text& source : asked.sources )
		stock::json_write_text ( to, source.get ( ) );

	stock::json_write_text ( to, "--out" );
	stock::json_write_text ( to, asked.folder.get ( ) );
	stock::json_end ( to );
	stock::json_key ( to, "group" );
	stock::json_begin_object ( to );
	workspaces_pair ( to, "kind", stock::text ( "build" ) );
	stock::json_key ( to, "isDefault" );
	stock::json_write_truth ( to, true );
	stock::json_end ( to );
	stock::json_key ( to, "problemMatcher" );
	stock::json_begin_object ( to );
	workspaces_pair ( to, "base", stock::text ( "$gcc" ) );
	workspaces_pair ( to, "fileLocation", stock::text ( "absolute" ) );
	stock::json_end ( to );
	stock::json_end ( to );
	stock::json_end ( to );
	stock::json_end ( to );

}

void code::workspaces_launch ( const build_request& asked, const stock::text& windowed, bool windows, stock::json_writer& to ) {

	stock::list < stock::text > words;

	workspaces_words ( asked.launch.empty ( ) ? stock::text ( "--editor" ) : asked.launch, words );
	stock::json_begin_object ( to );
	workspaces_pair ( to, "version", stock::text ( "0.2.0" ) );
	stock::json_key ( to, "configurations" );
	stock::json_begin_list ( to );
	stock::json_begin_object ( to );
	workspaces_pair ( to, "name", stock::text ( "Play in Lathe" ) );
	workspaces_pair ( to, "type", stock::text ( windows ? "cppvsdbg" : "cppdbg" ) );
	workspaces_pair ( to, "request", stock::text ( "launch" ) );
	workspaces_pair ( to, "preLaunchTask", stock::text ( "lathe build" ) );
	workspaces_pair ( to, "program", windowed );
	workspaces_pair ( to, "cwd", asked.folder );
	stock::json_key ( to, "args" );
	stock::json_begin_list ( to );

	for ( const stock::text& word : words )
		stock::json_write_text ( to, word.get ( ) );

	stock::json_end ( to );

	if ( !windows )
		workspaces_pair ( to, "MIMode", stock::text ( "gdb" ) );

	stock::json_end ( to );
	stock::json_end ( to );
	stock::json_end ( to );

}

void code::workspaces_write ( const build_request& asked, const stock::text& lathe, const stock::text& windowed, bool windows, stock::writer& out ) {

	stock::json_writer to;

	to.pretty = true;
	stock::json_begin_object ( to );
	stock::json_key ( to, "folders" );
	stock::json_begin_list ( to );
	stock::json_begin_object ( to );
	workspaces_pair ( to, "name", stock::path_name ( asked.folder ) );
	workspaces_pair ( to, "path", workspaces_source_folder ( asked ) );
	stock::json_end ( to );
	stock::json_end ( to );
	stock::json_key ( to, "settings" );
	stock::json_begin_object ( to );
	workspaces_pair ( to, "C_Cpp.default.compileCommands", stock::path_join ( asked.folder, stock::text ( "compile_commands.json" ) ) );
	stock::json_key ( to, "clangd.arguments" );
	stock::json_begin_list ( to );
	stock::json_write_text ( to, stock::writer ( ).add ( "--compile-commands-dir=" ).add ( asked.folder ).get ( ) );
	stock::json_end ( to );
	stock::json_end ( to );
	stock::json_key ( to, "tasks" );
	workspaces_tasks ( asked, lathe, to );
	stock::json_key ( to, "launch" );
	workspaces_launch ( asked, windowed, windows, to );
	stock::json_end ( to );
	out.add ( to.out.get ( ), to.out.size ( ) );

}