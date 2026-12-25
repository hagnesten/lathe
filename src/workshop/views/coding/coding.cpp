#include "workshop/views/coding/coding.h"
#include "workshop/referencing/referencing.h"
#include "workshop/views/code/code.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/menu/menu.h"
#include "gui/widgets/icon/icon.h"
#include "gui/layout/layout.h"
#include "os/files/files/files.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"

void workshop::views_coding_open ( shell& made, text_document& doc, text_spot spot ) {

	text_spot low = doc.anchor;
	text_spot high = doc.caret;

	if ( high.line < low.line || ( high.line == low.line && high.column < low.column ) ) {

		low = doc.caret;
		high = doc.anchor;

	}

	bool after = spot.line > low.line || ( spot.line == low.line && spot.column >= low.column );
	bool before = spot.line < high.line || ( spot.line == high.line && spot.column <= high.column );

	if ( !writing_selected ( doc ) || !after || !before )
		writing_move ( doc, spot, false );

	made.code.suggesting = false;
	made.code.menu.open = true;
	made.code.menu.shown = false;
	made.code.menu.x = made.ui.pointer.x;
	made.code.menu.y = made.ui.pointer.y;

}

void workshop::views_coding_menu ( shell& made ) {

	const coding_row rows [ CODING_ROWS ] = {
		{ coding_act::DEFINITION, "Go to Definition", "F12", gui::glyph::CODE },
		{ coding_act::DECLARATION, "Go to Declaration", "Ctrl+F12", gui::glyph::BLANK },
		{ coding_act::REFERENCES, "Find All References", "Shift+F12", gui::glyph::HIERARCHY },
		{ coding_act::BACK, "Go back", "Alt+Left", gui::glyph::BLANK },
		{ coding_act::PAIR, "Switch header and source", "Alt+O", gui::glyph::BLANK },
		{ coding_act::CUT, "Cut", "Ctrl+X", gui::glyph::BLANK, true },
		{ coding_act::COPY, "Copy", "Ctrl+C", gui::glyph::FILE },
		{ coding_act::PASTE, "Paste", "Ctrl+V", gui::glyph::BLANK },
		{ coding_act::SELECT_ALL, "Select all", "Ctrl+A", gui::glyph::BLANK },
		{ coding_act::COMMENT, "Comment or uncomment", "Ctrl+/", gui::glyph::BLANK, true },
		{ coding_act::DUPLICATE, "Duplicate", "Ctrl+D", gui::glyph::BLANK },
		{ coding_act::FIND, "Find", "Ctrl+F", gui::glyph::SEARCH, true },
		{ coding_act::SUGGEST, "Suggest names", "Ctrl+Space", gui::glyph::BLANK },
		{ coding_act::OUTSIDE, "Open in code editor", "", gui::glyph::BLANK }
	};
	gui::context& ui = made.ui;
	code_menu& menu = made.code.menu;

	if ( made.code.asked >= 0 ) {

		coding_act act = static_cast < coding_act > ( made.code.asked );

		made.code.asked = -1;

		if ( made.code.active >= 0 && made.code.active < made.code.docs.count ( ) )
			views_coding_run ( made, act );

	}

	if ( !menu.open )
		return;

	bool pressed = ( ui.pointer.down && !ui.was_down ) || ( ui.pointer.right && !ui.was_right );

	if ( made.code.active < 0 || made.code.active >= made.code.docs.count ( ) || ui.keys.escape || ( menu.shown && pressed && !gui::nodes_over_block ( ui ) ) ) {

		menu = code_menu ( );

		return;

	}

	const text_document& doc = made.code.docs [ made.code.active ];
	float height = static_cast < float > ( CODING_ROWS ) * made.look.control_height + made.look.space_small * 8.0f + 3.0f;
	gui::block room = gui::nodes_area ( ui, menu.x, menu.y );
	float x = stock::max ( room.x + made.look.space_small, stock::min ( menu.x, room.x + room.width - CODING_WIDTH - made.look.space ) );
	float y = stock::max ( room.y + made.look.space_small, stock::min ( menu.y, room.y + room.height - height - made.look.space_small ) );
	int32_t picked = -1;
	int32_t box = gui::overlay ( ui, "code menu", x, y, 0.0f, 0.0f, gui::tone::RAISED );

	menu.shown = true;
	ui.nodes [ box ].padding = made.look.space_small;
	gui::blocking ( ui, box );
	gui::size ( ui, gui::column ( ui, "least" ), CODING_WIDTH, 0.0f );
	gui::end ( ui );

	for ( int32_t i = 0; i < CODING_ROWS; i++ ) {

		if ( rows [ i ].first ) {

			int32_t line = gui::column ( ui, rows [ i ].keys );

			gui::size ( ui, line, 0.0f, 1.0f );
			ui.nodes [ line ].fill = gui::tone::BORDER;
			gui::end ( ui );

		}

		int32_t at = ui.nodes.count ( );

		if ( gui::menu_item ( ui, rows [ i ].words, rows [ i ].words, rows [ i ].keys, views_coding_ready ( made, doc, rows [ i ].act ), i ) )
			picked = i;

		gui::with_icon ( ui, at, rows [ i ].shape );

	}

	gui::end ( ui );

	if ( picked < 0 )
		return;

	menu = code_menu ( );
	ui.focus = made.code.editor;
	views_coding_run ( made, rows [ picked ].act );

}

bool workshop::views_coding_ready ( const shell& made, const text_document& doc, coding_act act ) {

	stock::text name;

	if ( act == coding_act::DEFINITION || act == coding_act::DECLARATION || act == coding_act::REFERENCES )
		return referencing_word_at ( doc.lines, doc.caret, name );

	if ( act == coding_act::BACK )
		return !made.code.trail.empty ( );

	return act != coding_act::PAIR || views_coding_pair ( doc.path, name );

}

void workshop::views_coding_run ( shell& made, coding_act act ) {

	text_document& doc = made.code.docs [ made.code.active ];
	stock::text name;

	made.code.reveal = true;

	if ( act == coding_act::DEFINITION || act == coding_act::DECLARATION ) {

		views_coding_go ( made, act == coding_act::DEFINITION ? declared_kind::DEFINITION : declared_kind::DECLARATION );

	} else if ( act == coding_act::REFERENCES ) {

		if ( referencing_word_at ( doc.lines, doc.caret, name ) )
			shell_act ( made, action_line ( "code_references" ).text ( "name", name ) );
		else
			shell_say ( made, "put the caret on a name to find its references" );

	} else if ( act == coding_act::BACK ) {

		views_coding_back ( made );

	} else if ( act == coding_act::PAIR ) {

		if ( views_coding_pair ( doc.path, name ) ) {

			views_coding_remember ( made );
			views_code_open ( made, name, 0 );

		} else {

			shell_say ( made, "this file has no header or source beside it" );

		}

	} else if ( act == coding_act::COMMENT ) {

		writing_comment ( doc );

	} else if ( act == coding_act::OUTSIDE ) {

		shell_act ( made, action_line ( "code_open" ).text ( "file", doc.path ).number ( "line", doc.caret.line + 1 ) );

	} else {

		const char* key = act == coding_act::CUT ? "X" : act == coding_act::COPY ? "C" : act == coding_act::PASTE ? "V" : act == coding_act::SELECT_ALL ? "A" : act == coding_act::DUPLICATE ? "D" : act == coding_act::FIND ? "F" : "Space";

		views_code_control ( made, doc, stock::text ( key ), false );

	}

}

void workshop::views_coding_go ( shell& made, declared_kind wanted ) {

	const text_document& doc = made.code.docs [ made.code.active ];
	stock::text name;
	stock::list < stock::text > files;
	stock::list < declared_place > places;
	text_spot local;

	if ( !referencing_word_at ( doc.lines, doc.caret, name ) ) {

		shell_say ( made, "put the caret on a name to go to it" );

		return;

	}

	if ( declaring_local ( doc.lines, doc.caret, name, local ) ) {

		views_coding_land ( made, doc.path, local.line + 1, local.column + 1, name.size ( ) );

		return;

	}

	if ( made.at && made.at->game )
		referencing_files ( stock::path_normalize ( project_path ( *made.at->game, made.at->game->module ) ), files );

	if ( !made.code.index.header.empty ( ) ) {

		stock::list < stock::text > headers;

		referencing_files ( stock::path_normalize ( stock::path_parent ( made.code.index.header ) ), headers );

		for ( const stock::text& one : headers )
			files.push ( one );

	}

	declaring_find ( files, &made.code.docs, name, places );

	int32_t best = declaring_best ( places, wanted, stock::path_normalize ( doc.path ), doc.caret.line + 1 );

	if ( best < 0 ) {

		shell_say ( made, stock::writer ( ).add ( "no definition of " ).add ( name ).add ( " in the game's code or the SDK" ).take ( ).get ( ) );

		return;

	}

	declared_place place = places [ best ];

	views_coding_land ( made, place.file, place.line, place.column, name.size ( ) );

}

void workshop::views_coding_land ( shell& made, const stock::text& path, int32_t line, int32_t column, int32_t size ) {

	stock::text file = path;

	views_coding_remember ( made );

	int32_t at = views_code_open ( made, file, line );

	if ( at < 0 )
		return;

	text_document& doc = made.code.docs [ at ];

	writing_move ( doc, text_spot { line - 1, column - 1 }, false );
	writing_move ( doc, text_spot { line - 1, column - 1 + size }, true );
	made.code.reveal = true;

}

void workshop::views_coding_remember ( shell& made ) {

	if ( made.code.active < 0 || made.code.active >= made.code.docs.count ( ) )
		return;

	code_stop stop;

	stop.path = made.code.docs [ made.code.active ].path;
	stop.at = made.code.docs [ made.code.active ].caret;

	if ( made.code.trail.count ( ) >= CODING_TRAIL_MOST )
		made.code.trail.remove ( 0 );

	made.code.trail.push ( stop );

}

void workshop::views_coding_back ( shell& made ) {

	if ( made.code.trail.empty ( ) ) {

		shell_say ( made, "there is nowhere to go back to" );

		return;

	}

	code_stop stop = made.code.trail.back ( );

	made.code.trail.pop ( );

	int32_t at = views_code_open ( made, stop.path, 0 );

	if ( at < 0 )
		return;

	writing_move ( made.code.docs [ at ], stop.at, false );
	made.code.reveal = true;

}

bool workshop::views_coding_pair ( const stock::text& path, stock::text& out ) {

	bool source = path.ends ( ".cpp" );

	if ( !source && !path.ends ( ".h" ) )
		return false;

	out = stock::writer ( ).add ( path.part ( 0, path.size ( ) - ( source ? 4 : 2 ) ) ).add ( source ? ".h" : ".cpp" ).take ( );

	return os::file_exists ( out );

}

void workshop::views_coding_color ( const shell& made, code_tone tone, float* out ) {

	int32_t at = static_cast < int32_t > ( tone );
	uint32_t chosen = at >= 0 && at < COLORING_TONES ? made.code_paint.colors [ made.dark ? 0 : 1 ] [ at ] : 0u;

	if ( chosen )
		coloring_hex ( chosen & 0xFFFFFFu, out );
	else
		coloring_color ( made.code_paint.scheme, tone, made.dark, out );

}