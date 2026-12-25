#include "workshop/editors/editors.h"
#include "workshop/browsing/browsing.h"
#include "workshop/project/project.h"
#include "code/build/workspaces/workspaces.h"
#include "os/files/files/files.h"
#include "os/process/environment/environment.h"
#include "os/process/spawn/spawn.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::editors_register ( action_registry& registry ) {

	const argument_row line = { .name = "line", .kind = argument_kind::WHOLE, .tip = "The line to go to in the file", .fallback = "0", .least = 0.0 };
	const char* choices = "automatic studio vscode";
	const action_row rows [ ] = {
		{
			.name = "code_open",
			.title = "Open in code editor",
			.shape = gui::glyph::CODE,
			.description = "Opens the game's code in Visual Studio or VS Code, the one picked in the settings: the whole game, which builds with Lathe and starts the editor under the debugger, or one file at a line.",
			.menu = "Game/Open/Open in code editor",
			.keywords = "visual studio vscode ide code script edit solution sln workspace debug",
			.journaled = false,
			.run = editors_open,
			.arguments = { { .name = "file", .tip = "A file of the game's code to open; the whole game when left out" }, line, { .name = "editor", .kind = argument_kind::CHOICE, .tip = "The program to open it in this once; the one picked in the settings when left out", .choices = choices } }
		},
		{
			.name = "code_editor_use",
			.title = "Code editor",
			.description = "Picks the program Open in code editor starts, for every project; automatic takes Visual Studio when it is installed and VS Code otherwise.",
			.keywords = "visual studio vscode ide external program preference",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = editors_use,
			.arguments = { { .name = "editor", .kind = argument_kind::CHOICE, .tip = "The program to use", .required = true, .choices = choices } }
		},
		{
			.name = "code_edit",
			.title = "Edit code",
			.shape = gui::glyph::SOURCE,
			.description = "Opens a file of the game's code in the Code view's editor, at a line when one is given.",
			.menu = "Game/Code/Edit code",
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
			.menu = "Game/Code/Find All References",
			.keywords = "references usages find uses symbol name where used callers",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = editors_references,
			.arguments = { { .name = "name", .tip = "The name to find, as the code writes it", .required = true } }
		},
		{
			.name = "code_analyze",
			.title = "Analyze code",
			.description = "Follows every path through the game's code without running it and lists what can go wrong in the Error List: empty pointers that are read, division by zero, values used before they are set.",
			.menu = "Game/Code/Analyze code",
			.keywords = "analyze static analysis lint bugs null pointer check code quality",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = editors_analyze
		},
		{
			.name = "code_save",
			.title = "Save code",
			.shape = gui::glyph::SAVE,
			.description = "Saves the file shown in the Code view's editor; the game's code builds again and swaps in while it runs.",
			.menu = "Game/Code/Save code",
			.shortcut = "Ctrl+S",
			.keywords = "code save write file",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = editors_save
		}
	};

	actions_rows ( registry, rows );

}

stock::text workshop::editors_place ( const action_context& at, const char* file ) {

	stock::text path ( file ? file : "" );

	if ( path.empty ( ) || !at.game )
		return path;

	stock::text own = browsing_place ( *at.game, path );

	return os::file_exists ( own ) ? own : path;

}

bool workshop::editors_edit ( action_context& at, const action_values& given, action_result& out ) {

	stock::text file = editors_place ( at, given.get ( "file" ) );
	const char* line_text = given.get ( "line" );
	int64_t line = 0;

	if ( line_text )
		stock::scan_number ( line_text, stock::length ( line_text ), line );

	if ( file.empty ( ) || !os::file_exists ( file ) ) {

		out.message = stock::writer ( ).add ( "there is no file " ).add ( file ).take ( );

		return false;

	}

	at.code_file->push ( stock::path_normalize ( file ) );
	at.code_line->push ( static_cast < int32_t > ( line ) );
	out.message = stock::writer ( ).add ( "editing " ).add ( stock::path_name ( file ) ).take ( );

	return true;

}

bool workshop::editors_analyze ( action_context& at, const action_values& given, action_result& out ) {

	code::analysis_run own;
	code::analysis_run& run = at.analysis ? *at.analysis : own;

	if ( at.game->module.empty ( ) ) {

		out.message = stock::text ( "this project has no code to analyze" );

		return false;

	}

	if ( !code::analyzing_prepare ( run, stock::path_normalize ( project_path ( *at.game, at.game->module ) ), out.message ) )
		return false;

	code::analyzing_start ( run );

	if ( at.analysis ) {

		out.message = stock::text ( "analyzing the game's code; the Error List shows what is found" );

		return true;

	}

	stock::writer lines;

	run.worker.join ( );
	code::analyzing_take ( run );
	code::problems_write ( run.found, lines );
	out.value = lines.take ( );
	out.message = code::analyzing_said ( run );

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
	out.message = stock::writer ( ).number ( hits.count ( ) ).add ( hits.count ( ) == 1 ? " reference to " : " references to " ).add ( name ).add ( " in " ).number ( count ).add ( count == 1 ? " file" : " files" ).take ( );

	return true;

}

bool workshop::editors_save ( action_context& at, const action_values& given, action_result& out ) {

	*at.code_save = true;
	out.message = stock::text ( "saving the code" );

	return true;

}

bool workshop::editors_use ( action_context& at, const action_values& given, action_result& out ) {

	int32_t editor = editors_parse ( given.get ( "editor" ) );

	*at.code_editor = editor;
	out.message = stock::writer ( ).add ( "code opens in " ).add ( editor == EDITORS_AUTOMATIC ? "Visual Studio when it is installed, or VS Code" : editors_title ( editor ) ).take ( );

	return true;

}

const char* workshop::editors_name ( int32_t editor ) {

	const char* names [ EDITORS_COUNT ] = { "automatic", "studio", "vscode" };

	return names [ stock::clamp ( editor, 0, EDITORS_COUNT - 1 ) ];

}

const char* workshop::editors_title ( int32_t editor ) {

	const char* titles [ EDITORS_COUNT ] = { "Automatic", "Visual Studio", "VS Code" };

	return titles [ stock::clamp ( editor, 0, EDITORS_COUNT - 1 ) ];

}

int32_t workshop::editors_parse ( const char* name ) {

	for ( int32_t i = 0; name && i < EDITORS_COUNT; i++ )
		if ( stock::text ( name ) == editors_name ( i ) )
			return i;

	return EDITORS_AUTOMATIC;

}

void workshop::editors_arguments ( int32_t editor, const stock::text& solution, const char* file, int64_t line, stock::text& out ) {

	stock::writer made;
	bool one_file = file && file [ 0 ];

	if ( editor == EDITORS_CODE ) {

		if ( !solution.empty ( ) )
			made.letter ( '"' ).add ( editors_workspace ( solution ) ).letter ( '"' );

		if ( one_file )
			made.add ( solution.empty ( ) ? "--goto \"" : " --goto \"" ).add ( file );

		if ( one_file && line > 0 )
			made.letter ( ':' ).number ( line );

		if ( one_file )
			made.letter ( '"' );

	} else if ( one_file ) {

		made.add ( "/Edit \"" ).add ( file ).letter ( '"' );

		if ( line > 0 )
			made.add ( " /Command \"Edit.GoTo " ).number ( line ).letter ( '"' );

	} else {

		made.letter ( '"' ).add ( solution ).letter ( '"' );

	}

	out = made.take ( );

}

stock::text workshop::editors_workspace ( const stock::text& solution ) {

	return stock::path_join ( stock::path_parent ( solution ), stock::writer ( ).add ( stock::path_stem ( solution ) ).add ( WORKSPACES_ENDING ).take ( ) );

}

bool workshop::editors_find_code ( stock::text& program ) {

	const char* names [ 2 ] = { "code.cmd", "code" };
	const char* roots [ 2 ] = { "LOCALAPPDATA", "ProgramFiles" };
	const char* folders [ 2 ] = { "Programs/Microsoft VS Code/Code.exe", "Microsoft VS Code/Code.exe" };
	const char* places [ 2 ] = { "/usr/share/code/bin/code", "/snap/bin/code" };
	stock::text root;

	for ( int32_t i = 0; i < 2; i++ ) {

		if ( !os::environment_get ( roots [ i ], root ) )
			continue;

		program = stock::path_join ( root, folders [ i ] );

		if ( os::file_exists ( program ) )
			return true;

	}

	if ( os::environment_search ( names, 2, program ) ) {

		if ( !program.ends ( ".cmd" ) )
			return true;

		program = stock::path_join ( stock::path_parent ( stock::path_parent ( stock::path_normalize ( program ) ) ), "Code.exe" );

		if ( os::file_exists ( program ) )
			return true;

	}

	for ( const char* place : places ) {

		program = stock::text ( place );

		if ( os::file_exists ( program ) )
			return true;

	}

	return false;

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

	stock::text place = editors_place ( at, given.get ( "file" ) );
	const char* file = place.get ( );
	const char* line_text = given.get ( "line" );
	int64_t line = 0;
	bool one_file = !place.empty ( );

	if ( line_text )
		stock::scan_number ( line_text, stock::length ( line_text ), line );

	if ( at.studio.empty ( ) && !one_file ) {

		out.message = stock::text ( "there is no game code here to open; open a project with a module" );

		return false;

	}

	const char* asked = given.get ( "editor" );
	int32_t wanted = asked && asked [ 0 ] ? editors_parse ( asked ) : at.code_editor ? *at.code_editor : EDITORS_AUTOMATIC;
	int32_t editor = wanted == EDITORS_CODE ? EDITORS_CODE : EDITORS_STUDIO;
	stock::text program;

	if ( !at.launch ) {

		editors_arguments ( editor, at.studio, file, line, out.value );
		out.message = stock::writer ( ).add ( editors_title ( editor ) ).add ( " would open with" ).take ( );

		return true;

	}

	bool found = editor == EDITORS_CODE ? editors_find_code ( program ) : editors_find_studio ( program );

	if ( !found && wanted == EDITORS_AUTOMATIC && editors_find_code ( program ) ) {

		editor = EDITORS_CODE;
		found = true;

	}

	editors_arguments ( editor, at.studio, file, line, out.value );

	if ( found ) {

		if ( !at.launch ( program, out.value, out.message ) )
			return false;

		out.message = stock::writer ( ).add ( one_file ? "opened the file in " : "opened the game's code in " ).add ( editors_title ( editor ) ).take ( );

		return true;

	}

	stock::text whole = editor == EDITORS_CODE ? editors_workspace ( at.studio ) : at.studio;

	if ( !at.launch ( one_file ? stock::text ( file ) : whole, stock::text ( ), out.message ) )
		return false;

	out.message = stock::writer ( ).add ( wanted == EDITORS_AUTOMATIC ? "Visual Studio and VS Code were" : editors_title ( editor ) ).add ( wanted == EDITORS_AUTOMATIC ? "" : " was" ).add ( " not found, so the system's own program for it opened it" ).take ( );

	return true;

}