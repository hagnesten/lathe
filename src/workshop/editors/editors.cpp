#include "workshop/editors/editors.h"
#include "os/files/files/files.h"
#include "os/process/environment/environment.h"
#include "os/process/spawn/spawn.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::editors_register ( action_registry& registry ) {

	stock::list < action_argument > place;
	action_definition made;
	stock::text why;

	place.push ( actions_argument ( "file", argument_kind::TEXT, "A file of the game's code to open; the game's whole solution when left out", false, "" ) );
	place.push ( actions_argument ( "line", argument_kind::WHOLE, "The line to go to in the file", false, "0" ) );
	place [ 1 ].least = 0.0;
	made.journaled = false;
	made.name = stock::text ( "code_open" );
	made.title = stock::text ( "Open in Visual Studio" );
	made.description = stock::text ( "Opens the game's code in Visual Studio: its solution, which builds with Lathe and starts the editor under the debugger, or one file at a line." );
	made.menu = stock::text ( "Game/Open in Visual Studio" );
	made.keywords = stock::text ( "visual studio ide code script edit solution sln debug" );
	made.arguments = place;
	made.run = editors_open;
	actions_register ( registry, made, why );

	stock::list < action_argument > edit = place;

	edit [ 0 ] = actions_argument ( "file", argument_kind::TEXT, "A file of the game's code to open in Lathe's code editor", true, nullptr );
	made.needs = ACTION_NEEDS_WINDOW;
	made.name = stock::text ( "code_edit" );
	made.title = stock::text ( "Edit code" );
	made.description = stock::text ( "Opens a file of the game's code in the Code view's editor, at a line when one is given." );
	made.menu = stock::text ( "Game/Edit code" );
	made.keywords = stock::text ( "code script edit source file open ide" );
	made.arguments = edit;
	made.run = editors_edit;
	actions_register ( registry, made, why );

	stock::list < action_argument > find;

	find.push ( actions_argument ( "name", argument_kind::TEXT, "The name to find, as the code writes it", true, nullptr ) );
	made.needs = ACTION_NEEDS_PROJECT;
	made.name = stock::text ( "code_references" );
	made.title = stock::text ( "Find All References" );
	made.description = stock::text ( "Finds every place the game's code uses a name, outside comments and text, including changes not saved yet, and lists them in the References view. Shift+F12 in the code editor finds the name under the caret." );
	made.menu = stock::text ( "Game/Find All References" );
	made.keywords = stock::text ( "references usages find uses symbol name where used callers" );
	made.arguments = find;
	made.run = editors_references;
	actions_register ( registry, made, why );

	made.needs = ACTION_NEEDS_WINDOW;
	made.arguments.clear ( );
	made.name = stock::text ( "code_save" );
	made.title = stock::text ( "Save code" );
	made.description = stock::text ( "Saves the file shown in the Code view's editor; the game's code builds again and swaps in while it runs." );
	made.menu = stock::text ( "Game/Save code" );
	made.keywords = stock::text ( "code save write file" );
	made.shortcut = stock::text ( "Ctrl+S" );
	made.run = editors_save;
	actions_register ( registry, made, why );

}

bool workshop::editors_edit ( action_context& at, const action_values& given, action_result& out ) {

	const char* file = given.get ( "file" );
	const char* line_text = given.get ( "line" );
	int64_t line = 0;

	if ( !at.code_file || !at.code_line ) {

		out.message = stock::text ( "there is no code editor here" );

		return false;

	}

	if ( line_text )
		stock::scan_number ( line_text, stock::length ( line_text ), line );

	if ( !file || !file [ 0 ] || !os::file_exists ( stock::text ( file ) ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "there is no file " ).add ( file ? file : "" ).get ( ) );

		return false;

	}

	at.code_file->push ( stock::path_normalize ( stock::text ( file ) ) );
	at.code_line->push ( static_cast < int32_t > ( line ) );
	out.message = stock::text ( stock::writer ( ).add ( "editing " ).add ( stock::path_name ( stock::text ( file ) ) ).get ( ) );

	return true;

}

bool workshop::editors_references ( action_context& at, const action_values& given, action_result& out ) {

	stock::text name ( given.get ( "name" ) );
	stock::list < stock::text > files;
	stock::list < reference_hit > hits;
	stock::writer lines;
	int32_t count = 0;

	if ( !referencing_name ( name ) ) {

		out.message = stock::text ( "give a name made of letters, digits and _" );

		return false;

	}

	referencing_files ( stock::path_normalize ( project_path ( *at.game, at.game->module ) ), files );
	referencing_find ( files, at.code_docs, name, hits );

	for ( int32_t i = 0; i < hits.count ( ); i++ ) {

		const reference_hit& one = hits [ i ];

		count += i == 0 || !( one.file == hits [ i - 1 ].file ) ? 1 : 0;
		lines.add ( one.file ).letter ( '(' ).number ( one.line ).letter ( ',' ).number ( one.column ).add ( "): " ).add ( one.text ).letter ( '\n' );

	}

	if ( at.references && at.references_name ) {

		*at.references = hits;
		*at.references_name = name;

	}

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::REFERENCES ) );

	out.value = stock::text ( lines.get ( ), lines.size ( ) );
	out.message = stock::text ( stock::writer ( ).number ( hits.count ( ) ).add ( hits.count ( ) == 1 ? " reference to " : " references to " ).add ( name ).add ( " in " ).number ( count ).add ( count == 1 ? " file" : " files" ).get ( ) );

	return true;

}

bool workshop::editors_save ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.code_save ) {

		out.message = stock::text ( "there is no code editor here" );

		return false;

	}

	*at.code_save = true;
	out.message = stock::text ( "saving the code" );

	return true;

}

void workshop::editors_arguments ( const stock::text& solution, const char* file, int64_t line, stock::text& out ) {

	stock::writer made;

	if ( file && file [ 0 ] ) {

		made.add ( "/Edit \"" ).add ( file ).letter ( '"' );

		if ( line > 0 )
			made.add ( " /Command \"Edit.GoTo " ).number ( line ).letter ( '"' );

	} else {

		made.letter ( '"' ).add ( solution ).letter ( '"' );

	}

	out = stock::text ( made.get ( ), made.size ( ) );

}

bool workshop::editors_find_studio ( stock::text& devenv ) {

	stock::text programs;

	if ( !os::environment_get ( "ProgramFiles(x86)", programs ) )
		return false;

	stock::text finder = stock::path_join ( programs, EDITORS_FINDER );

	if ( !os::file_exists ( finder ) )
		return false;

	os::process run;
	os::spawn_settings settings;

	settings.program = finder;
	settings.arguments.push ( stock::text ( "-latest" ) );
	settings.arguments.push ( stock::text ( "-property" ) );
	settings.arguments.push ( stock::text ( "productPath" ) );

	if ( !run.start ( settings ) || !run.wait ( EDITORS_WAIT ) )
		return false;

	stock::text said = run.output_text ( );
	int32_t end = 0;

	while ( end < said.size ( ) && said [ end ] != '\r' && said [ end ] != '\n' )
		end++;

	devenv = said.part ( 0, end );

	return !devenv.empty ( ) && os::file_exists ( devenv );

}

bool workshop::editors_open ( action_context& at, const action_values& given, action_result& out ) {

	const char* file = given.get ( "file" );
	const char* line_text = given.get ( "line" );
	int64_t line = 0;
	bool one_file = file && file [ 0 ];

	if ( line_text )
		stock::scan_number ( line_text, stock::length ( line_text ), line );

	if ( at.studio.empty ( ) && !one_file ) {

		out.message = stock::text ( "there is no game code here to open; open a project with a module" );

		return false;

	}

	stock::text arguments;

	editors_arguments ( at.studio, file, line, arguments );
	out.value = arguments;

	if ( !at.launch ) {

		out.message = stock::text ( "Visual Studio would open with" );

		return true;

	}

	stock::text devenv;

	if ( editors_find_studio ( devenv ) ) {

		if ( !at.launch ( devenv, arguments, out.message ) )
			return false;

		out.message = stock::text ( one_file ? "opened the file in Visual Studio" : "opened the game's code in Visual Studio" );

		return true;

	}

	if ( !at.launch ( one_file ? stock::text ( file ) : at.studio, stock::text ( ), out.message ) )
		return false;

	out.message = stock::text ( "Visual Studio was not found, so the system's own program for it opened it" );

	return true;

}