#include "tests/writing_tests/writing_tests.h"
#include "workshop/writing/writing.h"
#include "workshop/coloring/coloring.h"
#include "workshop/suggesting/suggesting.h"
#include "code/build/driver/driver.h"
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
	report.expect ( workshop::writing_visual ( stock::text ( "\tab" ), 2 ) == WRITING_TAB_WIDTH + 1 && workshop::writing_column_at ( stock::text ( "\tab" ), WRITING_TAB_WIDTH + 1 ) == 2, "tabs take a whole tab stop on screen" );

	workshop::text_spot from;
	workshop::text_spot to;

	workshop::writing_word ( doc, workshop::text_spot { 0, 6 }, from, to );
	report.expect ( from.column == 4 && to.column == 8, "a double click finds the word under it" );
	report.expect ( workshop::writing_find ( doc, stock::text ( "b =" ), true ) && doc.anchor.line == 1 && doc.anchor.column == 1 && doc.caret.column == 4, "find selects the next match" );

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
	os::folder_remove_tree ( root );

}

workshop::code_tone tests::writing_tone_at ( const workshop::code_line& line, int32_t column ) {

	for ( const workshop::code_run& run : line.runs )
		if ( column >= run.from && column < run.to )
			return run.tone;

	return workshop::code_tone::PLAIN;

}

void tests::coloring_marks_code ( check& report ) {

	stock::list < stock::text > lines;
	stock::list < stock::text > types;
	stock::list < workshop::code_line > out;

	lines.push ( stock::text ( "#include \"lathe/lathe.h\"" ) );
	lines.push ( stock::text ( "int32_t count = 42; /* start" ) );
	lines.push ( stock::text ( "still a comment */ player one;" ) );
	lines.push ( stock::text ( "lathe::log ( \"hi\" ); // done" ) );
	types.push ( stock::text ( "player" ) );
	workshop::coloring_lines ( lines, &types, out );

	if ( !report.expect ( out.count ( ) == 4, "every line gets its runs" ) )
		return;

	report.expect ( writing_tone_at ( out [ 0 ], 0 ) == workshop::code_tone::DIRECTIVE, "a directive is marked" );
	report.expect ( writing_tone_at ( out [ 1 ], 0 ) == workshop::code_tone::TYPE && writing_tone_at ( out [ 1 ], 16 ) == workshop::code_tone::NUMBER && writing_tone_at ( out [ 1 ], 22 ) == workshop::code_tone::COMMENT, "a built-in type, a number and a block comment are marked" );
	report.expect ( writing_tone_at ( out [ 2 ], 0 ) == workshop::code_tone::COMMENT && writing_tone_at ( out [ 2 ], 19 ) == workshop::code_tone::TYPE, "the comment carries on to the next line, and a game type is known" );
	report.expect ( writing_tone_at ( out [ 3 ], 0 ) == workshop::code_tone::SPACE_NAME && writing_tone_at ( out [ 3 ], 7 ) == workshop::code_tone::FUNCTION && writing_tone_at ( out [ 3 ], 14 ) == workshop::code_tone::STRING && writing_tone_at ( out [ 3 ], 24 ) == workshop::code_tone::COMMENT, "a namespace, a call, a string and a line comment are marked" );

	float dark [ 4 ] = { };
	float light [ 4 ] = { };

	workshop::coloring_color ( workshop::code_tone::KEYWORD, true, dark );
	workshop::coloring_color ( workshop::code_tone::KEYWORD, false, light );
	report.expect ( dark [ 3 ] > 0.0f && light [ 3 ] > 0.0f && dark [ 0 ] + dark [ 1 ] + dark [ 2 ] > light [ 0 ] + light [ 1 ] + light [ 2 ], "dark and light themes get their own colors, brighter on dark" );

}

void tests::suggesting_completes_names ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-suggesting", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text header = stock::path_join ( root, "game.h" );
	const char* written = "#pragma once\n\nnamespace game {\n\n\tstruct player {\n\n\t\tfloat speed = 0.0f;\n\t\tint32_t lives = 3;\n\n\t};\n\n\tenum class mood { CALM, ANGRY };\n\n\tvoid player_jump ( player& one, float height );\n\n}";
	workshop::suggestion_index index;
	workshop::text_document doc;
	workshop::suggestion_ask ask;
	stock::list < workshop::suggestion > found;
	const char* typed = "void f ( ) {\n\tgame::player hero;\n\thero.sp\n\tplayer_j\n\tgame::mood::AN\n\tret\n}";

	os::file_replace ( header, written, stock::length ( written ) );
	workshop::suggesting_build ( index, stock::text ( ), root );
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

}