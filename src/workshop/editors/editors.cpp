#include "workshop/editors/editors.h"
#include "os/files/files/files.h"
#include "os/process/environment/environment.h"
#include "os/process/spawn/spawn.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::editors_register ( action_registry& registry ) {

	const argument_row line = { .name = "line", .kind = argument_kind::WHOLE, .tip = "The line to go to in the file", .fallback = "0", .least = 0.0 };
	const action_row rows [ ] = {
		{
			.name = "code_open",
			.title = "Open in Visual Studio",
			.description = "Opens the game's code in Visual Studio: its solution, which builds with Lathe and starts the editor under the debugger, or one file at a line.",
			.menu = "Game/Open in Visual Studio",
			.keywords = "visual studio ide code script edit solution sln debug",
			.journaled = false,
			.run = editors_open,
			.arguments = { { .name = "file", .tip = "A file of the game's code to open; the game's whole solution when left out" }, line }
		},
		{
			.name = "code_edit",
			.title = "Edit code",
			.description = "Opens a file of the game's code in the Code view's editor, at a line when one is given.",
			.menu = "Game/Edit code",
			.keywords = "code script edit source file open ide",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = editors_edit,
			.arguments = { { .name = "file", .tip = "A file of the game's code to open in Lathe's code editor", .required = true }, line }
		},
		{
			.name = "code_references",
			.title = "Find All References",
			.description = "Finds every place the game's code uses a name, outside comments and text, including changes not saved yet, and lists them in the References view. Shift+F12 in the code editor finds the name under the caret.",
			.menu = "Game/Find All References",
			.keywords = "references usages find uses symbol name where used callers",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = editors_references,
			.arguments = { { .name = "name", .tip = "The name to find, as the code writes it", .required = true } }
		},
		{
			.name = "code_save",
			.title = "Save code",
			.description = "Saves the file shown in the Code view's editor; the game's code builds again and swaps in while it runs.",
			.menu = "Game/Save code",
			.shortcut = "Ctrl+S",
			.keywords = "code save write file",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = editors_save
		}
	};

	actions_rows ( registry, rows );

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