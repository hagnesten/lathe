#include "tests/writing_tests/writing_tests.h"
#include "workshop/writing/writing.h"
#include "workshop/coloring/coloring.h"
#include "workshop/suggesting/suggesting.h"
#include "workshop/referencing/referencing.h"
#include "code/build/driver/driver.h"
#include "code/build/outside/outside.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::writing_edits_and_undoes ( check& report ) {

	workshop::text_document doc;
	const char* start = "int a;\r\n\tb = 1;\r\nend";

	workshop::writing_set ( doc, start, stock::length ( start ) );
	report.expect ( doc.lines.count ( ) == 3 && doc.crlf && doc.lines [ 1 ] == "\tb = 1;", "a file is read into lines, remembering Windows line ends" );

	doc.caret = workshop::text_spot { 0, 5 };
	doc.anchor = doc.caret;
	workshop::writing_insert ( doc, stock::text ( "x" ), true );
	workshop::writing_insert ( doc, stock::text ( "y" ), true );
	workshop::writing_insert ( doc, stock::text ( "z" ), true );
	report.expect ( doc.lines [ 0 ] == "int axyz;" && doc.caret.column == 8 && doc.undo.count ( ) == 1 && workshop::writing_dirty ( doc ), "letters typed in a row are one step" );
	report.expect ( workshop::writing_undo ( doc ) && doc.lines [ 0 ] == "int a;" && doc.caret.column == 5 && !workshop::writing_dirty ( doc ), "and one undo takes them all back" );
	report.expect ( workshop::writing_redo ( doc ) && doc.lines [ 0 ] == "int axyz;", "redo brings them back" );

	doc.caret = workshop::text_spot { 1, 7 };
	doc.anchor = doc.caret;
	workshop::writing_newline ( doc );
	report.expect ( doc.lines.count ( ) == 4 && doc.lines [ 2 ] == "\t" && doc.caret.line == 2 && doc.caret.column == 1, "a new line keeps the indent of the one above" );

	doc.caret = workshop::text_spot { 0, 0 };
	doc.anchor = workshop::text_spot { 1, 3 };
	report.expect ( workshop::writing_selection ( doc ) == "int axyz;\n\tb " && workshop::writing_selected ( doc ), "a selection reads across lines" );

	workshop::writing_erase ( doc, false, false );
	report.expect ( doc.lines [ 0 ] == "= 1;" && doc.lines.count ( ) == 3, "erasing takes the selection away" );
	workshop::writing_undo ( doc );
	report.expect ( doc.lines [ 0 ] == "int axyz;" && doc.lines [ 1 ] == "\tb = 1;", "and undo puts it back" );

	doc.caret = workshop::text_spot { 0, 0 };
	doc.anchor = doc.caret;
	report.expect ( workshop::writing_step ( doc, doc.caret, 1, true ).column == 4 && workshop::writing_step ( doc, workshop::text_spot { 0, 8 }, -1, true ).column == 4, "a word step lands on the start of the next or last word" );

	workshop::text_document accents;

	accents.lines.clear ( );
	accents.lines.push ( stock::text ( "e\xCC\x81x" ) );
	report.expect ( workshop::writing_step ( accents, workshop::text_spot { 0, 0 }, 1, false ).column == 3 && workshop::writing_step ( accents, workshop::text_spot { 0, 3 }, -1, false ).column == 0, "a letter and its accent are one step" );
	report.expect ( workshop::writing_visual ( stock::text ( "\tab" ), 2 ) == WRITING_TAB_WIDTH + 1 && workshop::writing_column_at ( stock::text ( "\tab" ), WRITING_TAB_WIDTH + 1 ) == 2, "tabs take a whole tab stop on screen" );

	workshop::text_spot from;
	workshop::text_spot to;

	workshop::writing_word ( doc, workshop::text_spot { 0, 6 }, from, to );
	report.expect ( from.column == 4 && to.column == 8, "a double click finds the word under it" );
	report.expect ( workshop::writing_find ( doc, stock::text ( "b =" ), true ) && doc.anchor.line == 1 && doc.anchor.column == 1 && doc.caret.column == 4, "find selects the next match" );

}

void tests::writing_enter_indents_by_brackets ( check& report ) {

	workshop::text_document doc;
	const char* start = "void f ( int a ) {\n\tif ( a > 0 )\n\t\ta = 1;\n\tswitch ( a ) {\n\t\tcase 1:\n\t\t\tbreak;\n\t}\n\tcall ( a,\n\t\tb );\n\ttext = \"{ ( [\"; // {\n}";
	const int32_t rows [ 7 ] = { 1, 2, 4, 5, 7, 9, 10 };
	const int32_t wanted [ 7 ] = { 2, 1, 3, 3, 2, 1, 0 };
	const char* said [ 7 ] = { "after an if with no brace the next line goes in one more", "after its one statement the line comes back to the block", "a case's body goes in one past the case", "and stays there after break", "inside open parentheses a line goes in one more", "brackets in strings and comments do not count", "after the last brace the line is back at the left" };

	for ( int32_t i = 0; i < 7; i++ ) {

		workshop::writing_set ( doc, start, stock::length ( start ) );
		doc.caret = workshop::text_spot { rows [ i ], doc.lines [ rows [ i ] ].size ( ) };
		doc.anchor = doc.caret;
		workshop::writing_newline ( doc );

		stock::writer tabs;

		tabs.repeat ( '\t', wanted [ i ] );
		report.expect ( doc.lines [ rows [ i ] + 1 ] == stock::text ( tabs.get ( ), tabs.size ( ) ) && doc.caret.line == rows [ i ] + 1 && doc.caret.column == wanted [ i ], said [ i ] );

	}

	const char* pair = "void g ( ) {}";

	workshop::writing_set ( doc, pair, stock::length ( pair ) );
	doc.caret = workshop::text_spot { 0, 12 };
	doc.anchor = doc.caret;
	workshop::writing_newline ( doc );
	report.expect ( doc.lines.count ( ) == 3 && doc.lines [ 0 ] == "void g ( ) {" && doc.lines [ 1 ] == "\t" && doc.lines [ 2 ] == "}" && doc.caret.line == 1 && doc.caret.column == 1, "Enter between braces opens the block with the caret inside" );

	const char* before = "void h ( ) {\n\tif ( x ) {\n\t\tgo ( ); }\n}";

	workshop::writing_set ( doc, before, stock::length ( before ) );
	doc.caret = workshop::text_spot { 2, 9 };
	doc.anchor = doc.caret;
	workshop::writing_newline ( doc );
	report.expect ( doc.lines [ 2 ] == "\t\tgo ( );" && doc.lines [ 3 ] == "\t}" && doc.caret.line == 3 && doc.caret.column == 1, "Enter before a closing brace puts it under the line that opened it" );

	const char* blank = "void k ( ) {\n\t\n}";

	workshop::writing_set ( doc, blank, stock::length ( blank ) );
	doc.caret = workshop::text_spot { 1, 1 };
	doc.anchor = doc.caret;
	workshop::writing_newline ( doc );
	report.expect ( doc.lines [ 1 ].empty ( ) && doc.lines [ 2 ] == "\t" && doc.caret.line == 2, "a line left with only an indent is emptied, as Visual Studio leaves it" );

	const char* closing = "void m ( ) {\n\tif ( y ) {\n\t\t\t\t}\n}";
	int32_t opener = 0;

	workshop::writing_set ( doc, closing, stock::length ( closing ) );
	doc.caret = workshop::text_spot { 2, 5 };
	doc.anchor = doc.caret;
	workshop::writing_depth ( doc, workshop::text_spot { 2, 4 }, false, opener );
	workshop::writing_reindent ( doc, 2, opener );
	report.expect ( opener == 1 && doc.lines [ 2 ] == "\t}" && doc.caret.column == 2, "a closing brace typed on its own line lines up with the line that opened it" );

	const char* opening = "void n ( ) {\n\tif ( z )\n\t\t{";

	workshop::writing_set ( doc, opening, stock::length ( opening ) );
	report.expect ( workshop::writing_depth ( doc, workshop::text_spot { 2, 2 }, false, opener ) == 1, "an opening brace under an if lines up with the if" );

}

void tests::writing_indents_comments_and_saves ( check& report ) {

	workshop::text_document doc;
	const char* start = "void f ( ) {\n\treturn;\n}";

	workshop::writing_set ( doc, start, stock::length ( start ) );
	doc.caret = workshop::text_spot { 0, 0 };
	doc.anchor = workshop::text_spot { 2, 1 };
	workshop::writing_indent ( doc, false );
	report.expect ( doc.lines [ 0 ] == "\tvoid f ( ) {" && doc.lines [ 1 ] == "\t\treturn;" && doc.lines [ 2 ] == "\t}", "Tab on a selection indents every line" );
	workshop::writing_indent ( doc, true );
	report.expect ( doc.lines [ 0 ] == "void f ( ) {" && doc.lines [ 1 ] == "\treturn;", "and Shift+Tab takes the indent off again" );

	doc.caret = workshop::text_spot { 1, 3 };
	doc.anchor = doc.caret;
	workshop::writing_comment ( doc );
	report.expect ( doc.lines [ 1 ] == "\t// return;", "Ctrl+/ comments the line" );
	workshop::writing_comment ( doc );
	report.expect ( doc.lines [ 1 ] == "\treturn;", "and again takes the comment off" );

	workshop::writing_duplicate ( doc );
	report.expect ( doc.lines.count ( ) == 4 && doc.lines [ 2 ] == "\treturn;" && doc.caret.line == 2, "Ctrl+D duplicates the line under the caret" );
	workshop::writing_undo ( doc );

	doc.caret = workshop::text_spot { 0, 12 };
	doc.anchor = doc.caret;
	workshop::writing_newline ( doc );
	report.expect ( doc.lines [ 1 ] == "\t" && doc.caret.column == 1, "a new line after an opening brace goes in one more step" );
	workshop::writing_undo ( doc );

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-writing", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text path = stock::path_join ( root, "rules.cpp" );
	const char* windows = "a\r\nb";
	workshop::text_document file;
	stock::text why;
	stock::list < uint8_t > bytes;

	os::file_replace ( path, windows, stock::length ( windows ) );
	report.expect ( workshop::writing_load ( file, path, why ) && file.name == "rules.cpp" && file.lines.count ( ) == 2, "a file loads with its name" );

	file.caret = workshop::text_spot { 1, 1 };
	file.anchor = file.caret;
	workshop::writing_insert ( file, stock::text ( "c" ), true );
	report.expect ( workshop::writing_save ( file, why ) && !workshop::writing_dirty ( file ), "saving leaves nothing unsaved" );
	os::file_load ( path, bytes );
	report.expect ( stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ) == "a\r\nbc", "and writes the file with the line ends it had" );

	workshop::writing_undo ( file );
	workshop::writing_insert ( file, stock::text ( "d" ), true );
	report.expect ( workshop::writing_dirty ( file ), "undoing past a save and typing again is a change, though the step count matches" );

	stock::text long_path = stock::path_join ( root, "long.cpp" );
	stock::list < stock::text > files;
	stock::list < workshop::reference_hit > hits;
	os::file made;

	report.expect ( made.open ( long_path, os::file_mode::WRITE ) == os::file_error::NONE && made.write ( "speed", 5 ) == os::file_error::NONE && made.truncate ( WRITING_SIZE_MOST + 1048576 ) == os::file_error::NONE, "a file of 17 MB with one word in it is made" );
	made.close ( );
	report.expect ( !workshop::writing_load ( file, long_path, why ) && file.path == path, "a file past the limit is refused, and the open one stays" );
	report.same ( why, stock::writer ( ).add ( long_path ).add ( " is 17 MB; a file to edit is at most 16 MB" ).get ( ), "and the reason names its size and the limit" );
	files.push ( long_path );
	report.same ( workshop::referencing_find ( files, nullptr, stock::text ( "speed" ), hits ), 0, "a search for a name passes over it" );
	os::folder_remove_tree ( root );

}

workshop::code_tone tests::writing_tone_at ( const workshop::code_line& line, int32_t column ) {

	for ( const workshop::code_run& run : line.runs )
		if ( column >= run.from && column < run.to )
			return run.tone;

	return workshop::code_tone::PLAIN;

}

void tests::coloring_expects ( check& report, const stock::list < workshop::code_line >& out, const coloring_row* rows, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ )
		for ( const coloring_mark& mark : rows [ i ].marks )
			if ( mark.line >= 0 )
				report.expect ( mark.line < out.count ( ) && writing_tone_at ( out [ mark.line ], mark.column ) == mark.tone, stock::writer ( ).add ( rows [ i ].what ).add ( ": line " ).number ( mark.line ).add ( ", column " ).number ( mark.column ).get ( ) );

}

void tests::coloring_marks_code ( check& report ) {

	stock::list < stock::text > lines;
	stock::list < workshop::code_line > out;
	workshop::code_names names;

	lines.push ( stock::text ( "#include \"lathe/lathe.h\"" ) );
	lines.push ( stock::text ( "int32_t count = 42; /* start" ) );
	lines.push ( stock::text ( "still a comment */ player one;" ) );
	lines.push ( stock::text ( "lathe::log ( \"hi\\n\" ); // done" ) );
	workshop::coloring_names_platform ( names );
	workshop::coloring_name ( names, stock::text ( "player" ), COLORING_NAME_TYPE );
	workshop::coloring_lines ( lines, &names, out );

	if ( !report.expect ( out.count ( ) == 4, "every line gets its runs" ) )
		return;

	const coloring_row marks [ 4 ] = {
		{ .what = "a directive is gray and its file a string", .marks = { { 0, 0, workshop::code_tone::DIRECTIVE }, { 0, 9, workshop::code_tone::QUOTE }, { 0, 10, workshop::code_tone::STRING } } },
		{ .what = "a typedef'd integer is a type, a file-level name a global, then a number and a block comment", .marks = { { 1, 0, workshop::code_tone::TYPE }, { 1, 8, workshop::code_tone::GLOBAL }, { 1, 16, workshop::code_tone::NUMBER }, { 1, 22, workshop::code_tone::COMMENT } } },
		{ .what = "the comment carries on to the next line, and a game type is known", .marks = { { 2, 0, workshop::code_tone::COMMENT }, { 2, 19, workshop::code_tone::TYPE } } },
		{ .what = "a namespace, an operator, a call, a string with its quotes and escape, and a line comment", .marks = { { 3, 0, workshop::code_tone::NAMESPACE }, { 3, 5, workshop::code_tone::OPERATOR }, { 3, 7, workshop::code_tone::FUNCTION }, { 3, 13, workshop::code_tone::QUOTE }, { 3, 14, workshop::code_tone::STRING }, { 3, 16, workshop::code_tone::ESCAPE }, { 3, 26, workshop::code_tone::COMMENT } } }
	};

	coloring_expects ( report, out, marks, 4 );

	const char* bound [ 3 ] = { "void walk ( ) {", "\tauto& [ at, body ] = pair;", "\tat = body; }" };

	lines.clear ( );

	for ( const char* one : bound )
		lines.push ( stock::text ( one ) );

	workshop::coloring_lines ( lines, &names, out );

	const coloring_row bindings [ 1 ] = {
		{ .what = "names bound by auto [ ] are locals", .marks = { { 1, 9, workshop::code_tone::LOCAL }, { 1, 13, workshop::code_tone::LOCAL }, { 2, 1, workshop::code_tone::LOCAL }, { 2, 6, workshop::code_tone::LOCAL } } }
	};

	coloring_expects ( report, out, bindings, 1 );

	const char* code [ 24 ] = {
		"#pragma once",
		"#define HERO_SPEED 4.5f",
		"#if defined ( __linux__ )",
		"int linux_only = 1;",
		"#else",
		"int windows_too = 2;",
		"#endif",
		"namespace game {",
		"\tenum class mood : uint8_t { CALM, ANGRY };",
		"\tstruct hero {",
		"\t\tfloat speed = HERO_SPEED;",
		"\t\tmood feeling = mood::CALM;",
		"\t};",
		"}",
		"bool game_tick ( game::hero& one, int32_t steps ) {",
		"\tfloat total = 0.0f, spare = 1.0f;",
		"\tfor ( int32_t i = 0; i < steps; i++ ) {",
		"\t\tif ( one.feeling == game::mood::ANGRY )",
		"\t\t\tbreak;",
		"\t\ttotal += one.speed * spare;",
		"\t}",
		"\treturn sizeof ( total ) > 0 && 'x' != '\\t';",
		"}",
		"int after = game_tick;"
	};

	lines.clear ( );

	for ( const char* one : code )
		lines.push ( stock::text ( one ) );

	workshop::coloring_lines ( lines, &names, out );

	if ( !report.expect ( out.count ( ) == 24, "a whole file is colored" ) )
		return;

	const coloring_row whole [ 13 ] = {
		{ .what = "#pragma once is gray throughout", .marks = { { 0, 0, workshop::code_tone::DIRECTIVE }, { 0, 8, workshop::code_tone::DIRECTIVE } } },
		{ .what = "a macro is purple where it is defined and where it is used", .marks = { { 1, 8, workshop::code_tone::MACRO }, { 1, 19, workshop::code_tone::NUMBER }, { 10, 16, workshop::code_tone::MACRO } } },
		{ .what = "code for another system is grayed out and the branch taken is colored", .marks = { { 2, 4, workshop::code_tone::DIRECTIVE }, { 3, 0, workshop::code_tone::EXCLUDED }, { 3, 4, workshop::code_tone::EXCLUDED }, { 5, 0, workshop::code_tone::KEYWORD } } },
		{ .what = "a namespace is named in its own color", .marks = { { 7, 0, workshop::code_tone::KEYWORD }, { 7, 10, workshop::code_tone::NAMESPACE } } },
		{ .what = "an enum and its values share the enum color", .marks = { { 8, 12, workshop::code_tone::ENUM }, { 8, 19, workshop::code_tone::TYPE }, { 8, 29, workshop::code_tone::ENUM }, { 8, 35, workshop::code_tone::ENUM } } },
		{ .what = "a struct is a type, float a keyword, its members fields and a qualified value an enum", .marks = { { 9, 8, workshop::code_tone::TYPE }, { 10, 2, workshop::code_tone::KEYWORD }, { 10, 8, workshop::code_tone::FIELD }, { 11, 2, workshop::code_tone::ENUM }, { 11, 7, workshop::code_tone::FIELD }, { 11, 18, workshop::code_tone::ENUM }, { 11, 24, workshop::code_tone::ENUM } } },
		{ .what = "a function, its parameters and their types", .marks = { { 14, 5, workshop::code_tone::FUNCTION }, { 14, 17, workshop::code_tone::NAMESPACE }, { 14, 23, workshop::code_tone::TYPE }, { 14, 29, workshop::code_tone::PARAMETER }, { 14, 42, workshop::code_tone::PARAMETER } } },
		{ .what = "locals declared together are all locals", .marks = { { 15, 7, workshop::code_tone::LOCAL }, { 15, 23, workshop::code_tone::LOCAL } } },
		{ .what = "for is a control keyword; the counter is a local and the bound a parameter", .marks = { { 16, 1, workshop::code_tone::CONTROL }, { 16, 15, workshop::code_tone::LOCAL }, { 16, 22, workshop::code_tone::LOCAL }, { 16, 26, workshop::code_tone::PARAMETER } } },
		{ .what = "if and break are control keywords, a member is a field", .marks = { { 17, 2, workshop::code_tone::CONTROL }, { 17, 7, workshop::code_tone::PARAMETER }, { 17, 11, workshop::code_tone::FIELD }, { 17, 36, workshop::code_tone::ENUM }, { 18, 3, workshop::code_tone::CONTROL } } },
		{ .what = "a local keeps its color where it is used", .marks = { { 19, 2, workshop::code_tone::LOCAL }, { 19, 8, workshop::code_tone::OPERATOR }, { 19, 27, workshop::code_tone::LOCAL } } },
		{ .what = "return is control, sizeof a keyword, and character literals are strings", .marks = { { 21, 1, workshop::code_tone::CONTROL }, { 21, 8, workshop::code_tone::KEYWORD }, { 21, 17, workshop::code_tone::LOCAL }, { 21, 32, workshop::code_tone::QUOTE }, { 21, 33, workshop::code_tone::STRING }, { 21, 40, workshop::code_tone::ESCAPE } } },
		{ .what = "a function named without a call keeps the function color, after its scope ends", .marks = { { 23, 4, workshop::code_tone::GLOBAL }, { 23, 12, workshop::code_tone::FUNCTION } } }
	};

	coloring_expects ( report, out, whole, 13 );

	float color [ 4 ] = { };
	const workshop::code_tone tones [ 8 ] = { workshop::code_tone::KEYWORD, workshop::code_tone::CONTROL, workshop::code_tone::TYPE, workshop::code_tone::MACRO, workshop::code_tone::LOCAL, workshop::code_tone::STRING, workshop::code_tone::COMMENT, workshop::code_tone::PLAIN };
	const uint32_t darks [ 8 ] = { 0xFF7A90u, 0xFF7A90u, 0x5FD3BCu, 0xC9A2FFu, 0xE3E6EBu, 0xF0CB86u, 0x677182u, 0xE3E6EBu };
	const uint32_t lights [ 8 ] = { 0xC62A47u, 0xC62A47u, 0x0B7A6Bu, 0x7A3FC0u, 0x24292Fu, 0x8A5B00u, 0x7C8694u, 0x24292Fu };
	bool same = true;

	for ( int32_t i = 0; i < 8; i++ ) {

		for ( int32_t theme = 0; theme < 2; theme++ ) {

			uint32_t wanted = theme == 0 ? darks [ i ] : lights [ i ];

			workshop::coloring_color ( 0, tones [ i ], theme == 0, color );
			same = same && static_cast < uint32_t > ( color [ 0 ] * 255.0f + 0.5f ) == ( ( wanted >> 16 ) & 0xFFu ) && static_cast < uint32_t > ( color [ 1 ] * 255.0f + 0.5f ) == ( ( wanted >> 8 ) & 0xFFu ) && static_cast < uint32_t > ( color [ 2 ] * 255.0f + 0.5f ) == ( wanted & 0xFFu );

		}

	}

	report.expect ( same, "the code colors are Lathe's own for the dark and the light theme" );

}

void tests::suggesting_completes_names ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-suggesting", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text header = stock::path_join ( root, "game.h" );
	const char* written = "#pragma once\n\nnamespace game {\n\n\tstruct player {\n\n\t\tfloat speed = 0.0f;\n\t\tint32_t lives = 3;\n\n\t};\n\n\tenum class mood { CALM, ANGRY };\n\n\tvoid player_jump ( player& one, float height );\n\n#if defined ( CHEATS )\n\n\tvoid cheat_on ( );\n\n#endif\n\n}";
	const char* switches = "lathe libraries 1\ndefine \"CHEATS\"\n";
	workshop::suggestion_index index;
	workshop::text_document doc;
	workshop::suggestion_ask ask;
	stock::list < workshop::suggestion > found;
	const char* typed = "void f ( ) {\n\tgame::player hero;\n\thero.sp\n\tplayer_j\n\tgame::mood::AN\n\tret\n}";

	os::file_replace ( header, written, stock::length ( written ) );
	workshop::suggesting_build ( index, stock::text ( ), root );
	report.expect ( !workshop::suggesting_has ( index.items, stock::text ( "cheat_on" ) ), "a function behind a switch that is off is not offered" );
	os::file_replace ( stock::path_join ( root, stock::text ( OUTSIDE_FILE ) ), switches, stock::length ( switches ) );
	workshop::suggesting_build ( index, stock::text ( ), root );

	const uint32_t* known = index.names.kinds.find ( stock::text ( "CHEATS" ) );

	report.expect ( workshop::suggesting_has ( index.items, stock::text ( "cheat_on" ) ) && known && ( *known & COLORING_NAME_MACRO ) != 0, "the module's own switches are known to the editor" );
	workshop::writing_set ( doc, typed, stock::length ( typed ) );

	doc.caret = workshop::text_spot { 2, 8 };
	report.expect ( workshop::suggesting_context ( doc, ask ) && ask.members && ask.owner == "hero" && ask.prefix == "sp", "after a dot the members of the name before it are asked for" );
	workshop::suggesting_find ( index, doc, ask, found );
	report.expect ( !found.empty ( ) && found [ 0 ].name == "speed" && !workshop::suggesting_has ( found, stock::text ( "lives" ) ), "the variable's type is found, so its matching field comes first" );

	doc.caret = workshop::text_spot { 3, 9 };
	workshop::suggesting_context ( doc, ask );
	workshop::suggesting_find ( index, doc, ask, found );
	report.expect ( !found.empty ( ) && found [ 0 ].name == "player_jump" && found [ 0 ].kind == workshop::suggestion_kind::FUNCTION && found [ 0 ].detail.find ( "height" ) >= 0, "a function is offered with its parameters" );

	doc.caret = workshop::text_spot { 4, 15 };
	workshop::suggesting_context ( doc, ask );
	workshop::suggesting_find ( index, doc, ask, found );
	report.expect ( ask.owner == "mood" && !found.empty ( ) && found [ 0 ].name == "ANGRY", "after :: the names inside it are offered" );

	doc.caret = workshop::text_spot { 5, 4 };
	workshop::suggesting_context ( doc, ask );
	workshop::suggesting_find ( index, doc, ask, found );
	report.expect ( !found.empty ( ) && found [ 0 ].name == "return" && found [ 0 ].kind == workshop::suggestion_kind::KEYWORD, "keywords are offered too" );
	report.expect ( workshop::suggesting_score ( stock::text ( "player_jump" ), stock::text ( "pj" ) ) > 0 && workshop::suggesting_score ( stock::text ( "player_jump" ), stock::text ( "jp" ) ) < 0, "letters may skip ahead but must start the name" );

	const char* elsewhere = "void g ( ) {\n\tother::spin_once ( );\n\tother::sp\n}";

	workshop::writing_set ( doc, elsewhere, stock::length ( elsewhere ) );
	doc.caret = workshop::text_spot { 2, 10 };
	workshop::suggesting_context ( doc, ask );
	workshop::suggesting_find ( index, doc, ask, found );
	report.expect ( !found.empty ( ) && found [ 0 ].name == "spin_once", "a name the index does not know is offered from the file's own uses after the same ::" );

	stock::text sdk;

	if ( report.expect ( code::build_sdk_folder ( sdk ), "the SDK is found beside the program" ) ) {

		const char* game = "void f ( ) {\n\tlathe::cl\n}";

		workshop::suggesting_build ( index, stock::path_join ( sdk, "lathe.h" ), stock::text ( ) );
		workshop::writing_set ( doc, game, stock::length ( game ) );
		doc.caret = workshop::text_spot { 1, 10 };
		workshop::suggesting_context ( doc, ask );
		workshop::suggesting_find ( index, doc, ask, found );
		report.expect ( !found.empty ( ) && found [ 0 ].name == "clamp" && found [ 0 ].kind == workshop::suggestion_kind::FUNCTION, "the SDK's own functions are offered after lathe::" );

	}

	os::folder_remove_tree ( root );

}

void tests::writing_tests ( suite& into ) {

	into.add ( "coloring_marks_code", coloring_marks_code );
	into.add ( "suggesting_completes_names", suggesting_completes_names );
	into.add ( "writing_edits_and_undoes", writing_edits_and_undoes );
	into.add ( "writing_indents_comments_and_saves", writing_indents_comments_and_saves );
	into.add ( "writing_enter_indents_by_brackets", writing_enter_indents_by_brackets );

}