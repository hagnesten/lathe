#include "workshop/views/coding/coding.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/code/code.h"
#include "workshop/views/content/content.h"
#include "workshop/editors/editors.h"
#include "workshop/project/project.h"
#include "code/build/driver/driver.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/viewport/viewport.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/icon/icon.h"
#include "gui/paint/paint.h"
#include "fonts/text/layout/layout.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_code ( shell& made ) {

	gui::context& ui = made.ui;

	for ( int32_t i = 0; i < made.code.wanted.count ( ); i++ )
		views_code_open ( made, made.code.wanted [ i ], i < made.code.wanted_line.count ( ) ? made.code.wanted_line [ i ] : 0 );

	made.code.wanted.clear ( );
	made.code.wanted_line.clear ( );

	int32_t box = gui::panel ( ui, "code", gui::tone::PANEL, made.look.space_small, made.look.space_small );

	gui::grow ( ui, box, 1.0f );

	int32_t stack = gui::column ( ui, "code stack", 0.0f, 0.0f );

	gui::grow ( ui, stack, 1.0f );
	views_code_tabs ( made );

	if ( !made.recovery.files.empty ( ) )
		views_code_recovered ( made );

	if ( made.code.active >= 0 && made.code.active < made.code.docs.count ( ) ) {

		if ( made.code.finding )
			views_code_find ( made );

		int32_t at = gui::viewport ( ui, "code editor", views_code_draw, &made );
		uint64_t id = ui.nodes [ at ].id;
		const gui::node* before = gui::nodes_before ( ui, id );

		made.code.editor = id;
		gui::grow ( ui, at, 1.0f );
		gui::end ( ui );

		if ( before )
			views_code_editor ( made, before->x, before->y, before->width, before->height, id );

		if ( !made.errors.problems.items.empty ( ) )
			views_code_problems ( made, true );

	} else {

		gui::end ( ui );

		int32_t said = gui::label ( ui, "Double-click a .cpp or .h file in Content, or a problem, to edit it here", gui::tone::TEXT_DIM );

		ui.nodes [ said ].inset = made.look.space_small;
		gui::keep_start ( ui, said );
		views_code_problems ( made, false );

	}

	gui::end ( ui );

}

void workshop::views_code_tabs ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, "code tabs", 2.0f );
	int32_t closing = -1;

	gui::size ( ui, row, 0.0f, CODE_TABS );
	gui::align ( ui, row, gui::node_align::CENTER );

	for ( int32_t i = 0; i < made.code.docs.count ( ); i++ )
		if ( views_code_tab ( made, i ) )
			closing = i;

	if ( made.code.docs.empty ( ) ) {

		int32_t said = gui::label ( ui, "No file open", gui::tone::TEXT_DIM );

		ui.nodes [ said ].inset = made.look.space_small;

	}

	gui::space ( ui, "middle", 1.0f );

	bool dirty = made.code.active >= 0 && made.code.active < made.code.docs.count ( ) && writing_dirty ( made.code.docs [ made.code.active ] );

	if ( made.code.active >= 0 && shell_icon_tool ( made, "Save code", "code_save", gui::glyph::SAVE, gui::tone::NONE, dirty ) )
		shell_act ( made, "code_save" );

	if ( made.at && !made.at->studio.empty ( ) && shell_icon_tool ( made, stock::writer ( ).add ( "Open in " ).add ( made.code_editor == EDITORS_AUTOMATIC ? "code editor" : editors_title ( made.code_editor ) ).take ( ).get ( ), "code_open", gui::glyph::CODE, gui::tone::NONE ) )
		shell_act ( made, "code_open" );

	gui::end ( ui );

	if ( closing >= 0 )
		views_code_close ( made, closing );

}

bool workshop::views_code_tab ( shell& made, int32_t index ) {

	gui::context& ui = made.ui;
	const text_document& doc = made.code.docs [ index ];
	stock::writer key;
	stock::writer name;

	key.add ( "code tab " ).number ( index );
	name.add ( doc.name );

	if ( writing_dirty ( doc ) )
		name.add ( " \xE2\x80\xA2" );

	int32_t tab = gui::row ( ui, key.get ( ), 0.0f );
	bool active = index == made.code.active;
	const gui::node* was = gui::nodes_before ( ui, ui.nodes [ tab ].id );
	bool hovered = was && ui.pointer.inside && ui.pointer.x >= was->x && ui.pointer.x < was->x + was->width && ui.pointer.y >= was->y && ui.pointer.y < was->y + was->height;
	float side = made.look.control_height - 6.0f;
	bool closing = false;

	gui::align ( ui, tab, gui::node_align::CENTER );
	ui.nodes [ tab ].want_height = CODE_TABS;
	ui.nodes [ tab ].padding = made.look.space_small;
	ui.nodes [ tab ].radius = made.look.radius;
	ui.nodes [ tab ].top_rounded = true;
	ui.nodes [ tab ].fill = active ? gui::tone::BACKGROUND : hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;

	int32_t at = ui.nodes.count ( );
	gui::glyph shape = gui::glyph::FILE;
	float color [ 4 ] = { };
	bool tinted = views_content_mark ( doc.path, listing_kind::CODE, shape, color );

	if ( gui::selectable ( ui, name.get ( ), false, index ) ) {

		made.code.active = index;
		made.code.suggesting = false;

	}

	gui::with_icon ( ui, at, shape );
	ui.nodes [ at ].tinted = tinted;
	ui.nodes [ at ].ink = active ? gui::tone::TEXT : gui::tone::TEXT_DIM;
	ui.nodes [ at ].hover_fill = gui::tone::NONE;
	ui.nodes [ at ].padding = made.look.space_small;
	ui.nodes [ at ].want_height = CODE_TABS;
	ui.nodes [ at ].glow = 0.0f;
	ui.nodes [ at ].press_glow = 0.0f;
	ui.nodes [ at ].flat = true;

	for ( int32_t c = 0; c < 4; c++ )
		ui.nodes [ at ].color [ c ] = color [ c ];

	if ( active || hovered ) {

		int32_t shut = ui.nodes.count ( );

		closing = gui::button ( ui, "Close file", index );
		gui::with_icon ( ui, shut, gui::glyph::CLOSE_WINDOW );
		gui::icon_only ( ui, shut );
		gui::flat ( ui, shut );
		ui.nodes [ shut ].want_width = side;
		ui.nodes [ shut ].want_height = side;
		ui.nodes [ shut ].icon_size = 8.0f;

	} else {

		int32_t room = gui::row ( ui, "close room", 0.0f );

		gui::size ( ui, room, side, side );
		gui::end ( ui );

	}

	gui::end ( ui );

	return closing;

}

void workshop::views_code_find ( shell& made ) {

	gui::context& ui = made.ui;
	text_document& doc = made.code.docs [ made.code.active ];
	int32_t row = gui::row ( ui, "code find", made.look.space_small );
	stock::text typed;

	gui::align ( ui, row, gui::node_align::CENTER );

	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "code find words", made.code.find.get ( ), typed ) ) ) {

		made.code.find = typed;
		writing_find ( doc, made.code.find, true );
		made.code.reveal = true;

	}

	gui::field_hint ( ui, field, "Find" );
	gui::with_icon ( ui, field, gui::glyph::SEARCH, gui::tone::TEXT_DIM );
	ui.nodes [ field ].want_width = CODE_FIND_WIDTH;

	if ( made.code.find_focus ) {

		made.code.find_focus = false;
		ui.focus = ui.nodes [ field ].id;
		ui.editing = made.code.find;
		ui.caret = made.code.find.size ( );

	}

	if ( gui::button ( ui, "Next" ) ) {

		writing_find ( doc, ui.focus == ui.nodes [ field ].id ? ui.editing : made.code.find, true );
		made.code.reveal = true;

	}

	if ( gui::button ( ui, "Done" ) )
		made.code.finding = false;

	gui::end ( ui );

}

void workshop::views_code_problems ( shell& made, bool compact ) {

	gui::context& ui = made.ui;

	if ( made.errors.problems.items.empty ( ) ) {

		if ( !compact ) {

			int32_t said = gui::label ( ui, "No build problems", gui::tone::TEXT_DIM );

			ui.nodes [ said ].inset = made.look.space_small;

		}

		return;

	}

	int32_t list = gui::scroller ( ui, "problems", 0.0f, made.look.space_small );
	int32_t rows = stock::min ( made.errors.problems.items.count ( ), CODE_PROBLEM_ROWS );
	stock::text opening;

	if ( compact ) {

		ui.nodes [ list ].want_height = static_cast < float > ( rows ) * made.look.control_height + made.look.space_small * 2.0f;
		ui.nodes [ list ].grow = 0.0f;

	} else {

		gui::grow ( ui, list, 1.0f );

	}

	for ( int32_t i = 0; i < made.errors.problems.items.count ( ); i++ ) {

		const code::problem& one = made.errors.problems.items [ i ];
		stock::writer row;
		int32_t at = ui.nodes.count ( );

		row.add ( stock::path_name ( one.file ) ).letter ( ':' ).number ( one.line ).letter ( ':' ).number ( one.column ).add ( "  " ).add ( code::problem_level_name ( one.level ) ).add ( ": " ).add ( one.message );

		if ( gui::selectable ( ui, row.get ( ), made.errors.picked == i, i ) ) {

			made.errors.picked = i;
			opening = action_line ( "code_edit" ).text ( "file", one.file ).number ( "line", one.line ).take ( );

		}

		gui::with_icon ( ui, at, gui::glyph::WARNING, one.level == code::problem_level::ERROR ? gui::tone::DANGER : one.level == code::problem_level::WARNING ? gui::tone::WARNING : gui::tone::TEXT_DIM );

	}

	gui::end ( ui );

	if ( !opening.empty ( ) )
		shell_act ( made, opening.get ( ) );

}

void workshop::views_code_editor ( shell& made, float x, float y, float width, float height, uint64_t id ) {

	gui::context& ui = made.ui;
	text_document& doc = made.code.docs [ made.code.active ];
	bool started = ui.pointer.down && !ui.was_down;
	code_hands at;

	at.y = y;
	at.left = x + views_code_gutter ( made, doc );
	at.over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );
	views_code_metrics ( made, at.advance, at.line );
	made.code.box [ 0 ] = x;
	made.code.box [ 1 ] = y;
	made.code.box [ 2 ] = width;
	made.code.box [ 3 ] = height;

	if ( at.over && ui.pointer.x >= at.left && made.cursor == SHELL_CURSOR_ARROW )
		made.cursor = SHELL_CURSOR_TEXT;

	made.code.pointed = at.over;

	if ( at.over && ui.pointer.wheel != 0.0f && !ui.wheel_used ) {

		doc.scroll_y -= ui.pointer.wheel * at.line * CODE_WHEEL_LINES;
		ui.wheel_used = true;

	}

	if ( started && made.code.suggesting && views_code_press_popup ( made, doc ) )
		started = false;

	views_code_press ( made, doc, at, started, id );

	if ( ui.focus == id )
		views_code_keys ( made, doc, height );

	if ( ui.focus == id )
		views_code_share_selection ( made, doc );

	if ( made.code.reveal ) {

		made.code.reveal = false;
		views_code_reveal ( made, doc, width, height );

	}

	views_code_popup_follow ( made );

	float most = stock::max ( 0.0f, static_cast < float > ( doc.lines.count ( ) ) * at.line - height + at.line * 3.0f );

	doc.scroll_y = stock::clamp ( doc.scroll_y, 0.0f, most );
	doc.scroll_x = stock::max ( 0.0f, doc.scroll_x );
	made.code.hovered_problem = at.over ? views_code_problem_under ( made, doc, at ) : -1;

}

bool workshop::views_code_press_popup ( shell& made, text_document& doc ) {

	const gui::context& ui = made.ui;
	float popup [ 4 ] = { };

	views_code_popup_box ( made, doc, popup );

	if ( !gui::input_hits ( ui.pointer, popup [ 0 ], popup [ 1 ], popup [ 2 ], popup [ 3 ] ) )
		return false;

	int32_t row = static_cast < int32_t > ( stock::floor ( ( ui.pointer.y - popup [ 1 ] - made.look.space_small ) / CODE_POPUP_ROW ) );

	if ( row >= 0 && row < views_code_popup_rows ( made ) && made.code.popup_first + row < made.code.suggested.count ( ) ) {

		made.code.pick = made.code.popup_first + row;
		views_code_accept ( made, doc );

	}

	return true;

}

void workshop::views_code_press ( shell& made, text_document& doc, const code_hands& at, bool started, uint64_t id ) {

	gui::context& ui = made.ui;
	text_spot spot = views_code_spot ( made, doc, at.left, at.y, ui.pointer.x, ui.pointer.y );

	if ( started && at.over ) {

		ui.focus = id;
		made.code.suggesting = false;

		if ( ui.pointer.twice ) {

			text_spot from;
			text_spot to;

			writing_word ( doc, spot, from, to );
			doc.anchor = from;
			doc.caret = to;
			writing_end_typing ( doc );

		} else if ( ui.pointer.control && ui.pointer.x >= at.left ) {

			writing_move ( doc, spot, false );
			made.code.asked = static_cast < int32_t > ( coding_act::DEFINITION );

			return;

		} else {

			writing_move ( doc, spot, ui.pointer.shift );
			made.code.selecting = true;

		}

		doc.want_visual = -1;

	} else if ( started && ui.focus == id ) {

		ui.focus = 0;

	}

	if ( made.code.selecting && ui.pointer.down && !started )
		writing_move ( doc, spot, true );

	if ( !ui.pointer.down )
		made.code.selecting = false;

	if ( ui.pointer.right && !ui.was_right && at.over && ui.pointer.x >= at.left ) {

		ui.focus = id;
		views_coding_open ( made, doc, spot );

	}

	if ( ui.pointer.middle && at.over && ui.pointer.x >= at.left ) {

		ui.focus = id;
		made.code.suggesting = false;
		writing_move ( doc, spot, false );
		views_code_middle ( made, doc );
		doc.want_visual = -1;

	}

}

void workshop::views_code_share_selection ( shell& made, const text_document& doc ) {

	gui::context& ui = made.ui;

	if ( !writing_selected ( doc ) || !ui.clipboard.select )
		return;

	stock::text picked = writing_selection ( doc );

	if ( picked == ui.clipboard.shared )
		return;

	ui.clipboard.shared = picked;
	ui.clipboard.select ( ui.clipboard.given, picked );

}

int32_t workshop::views_code_problem_under ( const shell& made, const text_document& doc, const code_hands& at ) {

	const gui::pointer_state& pointer = made.ui.pointer;
	int32_t found = -1;

	for ( int32_t i = 0; i < made.errors.problems.items.count ( ); i++ ) {

		const code::problem& one = made.errors.problems.items [ i ];
		int32_t row = one.line - 1;

		if ( !views_code_same_file ( one.file, doc.path ) || row < 0 || row >= doc.lines.count ( ) )
			continue;

		const stock::text& here = doc.lines [ row ];
		int32_t from = stock::clamp ( one.column - 1, 0, here.size ( ) );
		int32_t to = from;

		while ( to < here.size ( ) && writing_word_letter ( here [ to ] ) )
			to++;

		to = to == from ? stock::min ( from + 1, here.size ( ) ) : to;

		line_span span;

		views_code_span ( made, here, at.advance, span );

		float ends [ 2 ] = { spanning_x ( span, here, from ), spanning_x ( span, here, to ) };
		float x0 = at.left + CODE_MARGIN + stock::min ( ends [ 0 ], ends [ 1 ] ) - doc.scroll_x;
		float x1 = at.left + CODE_MARGIN + stock::max ( ends [ 0 ], ends [ 1 ] ) - doc.scroll_x;
		float top = at.y + static_cast < float > ( row ) * at.line - doc.scroll_y;

		if ( pointer.x >= x0 && pointer.x <= stock::max ( x1, x0 + at.advance ) && pointer.y >= top && pointer.y < top + at.line )
			found = i;

	}

	return found;

}

void workshop::views_code_keys ( shell& made, text_document& doc, float height ) {

	gui::context& ui = made.ui;
	bool changed = false;

	for ( const stock::text& chord : ui.keys.chords )
		changed = views_code_command ( made, doc, chord, height ) || changed;

	if ( !ui.keys.typed.empty ( ) && !( ui.pointer.control && !ui.pointer.alt ) ) {

		views_code_typed ( made, doc, ui.keys.typed );
		changed = true;

	}

	if ( changed )
		made.code.reveal = true;

}

bool workshop::views_code_command ( shell& made, text_document& doc, const stock::text& chord, float height ) {

	stock::text key = chord;
	bool control = false;
	bool shift = false;
	float advance = 0.0f;
	float line = 0.0f;

	views_code_metrics ( made, advance, line );

	for ( int32_t round = 0; round < 3; round++ ) {

		if ( key.starts ( "Ctrl+" ) ) {

			control = true;
			key = key.part ( 5, key.size ( ) - 5 );

		} else if ( key.starts ( "Shift+" ) ) {

			shift = true;
			key = key.part ( 6, key.size ( ) - 6 );

		} else if ( key.starts ( "Alt+" ) ) {

			key = key.part ( 4, key.size ( ) - 4 );

		}

	}

	int32_t page = stock::max ( 1, static_cast < int32_t > ( height / line ) - 1 );

	if ( key == "F12" ) {

		made.code.suggesting = false;
		made.code.asked = static_cast < int32_t > ( shift ? coding_act::REFERENCES : control ? coding_act::DECLARATION : coding_act::DEFINITION );

		return false;

	}

	if ( chord == "Alt+Left" || chord == "Alt+O" ) {

		made.code.suggesting = false;
		made.code.asked = static_cast < int32_t > ( chord == "Alt+O" ? coding_act::PAIR : coding_act::BACK );

		return false;

	}

	if ( views_code_travel ( made, doc, key, control, shift, page ) )
		return true;

	if ( key == "Backspace" || key == "Delete" ) {

		writing_erase ( doc, key == "Delete", control );

		if ( made.code.suggesting )
			views_code_suggest ( made, doc, false );

		return true;

	}

	if ( key == "Enter" ) {

		if ( made.code.suggesting )
			views_code_accept ( made, doc );
		else
			writing_newline ( doc );

		return true;

	}

	if ( key == "Tab" ) {

		if ( made.code.suggesting )
			views_code_accept ( made, doc );
		else
			writing_indent ( doc, shift );

		return true;

	}

	if ( key == "Escape" ) {

		if ( made.code.suggesting )
			made.code.suggesting = false;
		else if ( made.code.finding )
			made.code.finding = false;
		else
			made.ui.focus = 0;

		return true;

	}

	if ( key == "F3" ) {

		writing_find ( doc, made.code.find, !shift );

		return true;

	}

	return control && views_code_control ( made, doc, key, shift );

}

bool workshop::views_code_control ( shell& made, text_document& doc, const stock::text& key, bool shift ) {

	made.code.suggesting = key == "Space";

	if ( key == "Z" && !shift )
		writing_undo ( doc );
	else if ( key == "Y" || key == "Z" )
		writing_redo ( doc );
	else if ( key == "S" )
		views_code_save ( made, made.code.active );
	else if ( key == "A" )
		writing_select_all ( doc );
	else if ( key == "C" || key == "X" )
		views_code_copy ( made, doc, key == "X" );
	else if ( key == "V" )
		views_code_paste ( made, doc );
	else if ( key == "D" )
		writing_duplicate ( doc );
	else if ( key == "/" )
		writing_comment ( doc );
	else if ( key == "Space" )
		views_code_suggest ( made, doc, true );
	else if ( key == "F" ) {

		made.code.finding = true;
		made.code.find_focus = true;

		if ( writing_selected ( doc ) && writing_selection ( doc ).find ( "\n" ) < 0 )
			made.code.find = writing_selection ( doc );

	} else {

		return false;

	}

	return true;

}

bool workshop::views_code_travel ( shell& made, text_document& doc, const stock::text& key, bool control, bool shift, int32_t page ) {

	if ( key == "Left" || key == "Right" ) {

		int32_t way = key == "Left" ? -1 : 1;
		text_spot from;
		text_spot to;

		made.code.suggesting = false;
		writing_range ( doc, from, to );

		if ( !shift && !control && writing_selected ( doc ) )
			writing_move ( doc, way < 0 ? from : to, false );
		else
			writing_move ( doc, writing_step ( doc, doc.caret, way, control ), shift );

		doc.want_visual = -1;

		return true;

	}

	if ( key == "Up" || key == "Down" ) {

		int32_t way = key == "Up" ? -1 : 1;

		if ( made.code.suggesting && !shift && !made.code.suggested.empty ( ) ) {

			made.code.pick = ( made.code.pick + way + made.code.suggested.count ( ) ) % made.code.suggested.count ( );

			return true;

		}

		writing_move ( doc, writing_vertical ( doc, way ), shift );

		return true;

	}

	if ( key == "Page Up" || key == "Page Down" ) {

		made.code.suggesting = false;
		writing_move ( doc, writing_vertical ( doc, key == "Page Up" ? -page : page ), shift );

		return true;

	}

	if ( key == "Home" || key == "End" ) {

		text_spot to = doc.caret;
		const stock::text& here = doc.lines [ doc.caret.line ];

		made.code.suggesting = false;

		if ( control )
			to = key == "Home" ? text_spot ( ) : text_spot { doc.lines.count ( ) - 1, doc.lines.back ( ).size ( ) };
		else if ( key == "End" )
			to.column = here.size ( );
		else
			to.column = doc.caret.column == writing_indent_of ( here ) ? 0 : writing_indent_of ( here );

		writing_move ( doc, to, shift );
		doc.want_visual = -1;

		return true;

	}

	return false;

}

void workshop::views_code_typed ( shell& made, text_document& doc, const stock::text& typed ) {

	writing_insert ( doc, typed, true );

	char last = typed [ typed.size ( ) - 1 ];
	const stock::text& here = doc.lines [ doc.caret.line ];

	if ( ( typed == "}" || typed == "{" ) && doc.caret.column == writing_indent_of ( here ) + 1 ) {

		int32_t opener = 0;
		int32_t depth = writing_depth ( doc, text_spot { doc.caret.line, doc.caret.column - 1 }, false, opener );

		writing_end_typing ( doc );
		writing_reindent ( doc, doc.caret.line, typed == "}" ? opener : depth );

	}

	if ( writing_word_letter ( last ) || last == '.' || last == ':' || last == '>' )
		views_code_suggest ( made, doc, false );
	else
		made.code.suggesting = false;

}

void workshop::views_code_suggest ( shell& made, text_document& doc, bool forced ) {

	suggestion_ask ask;

	views_code_index ( made );

	if ( !suggesting_context ( doc, ask ) && !forced ) {

		made.code.suggesting = false;

		return;

	}

	if ( !forced && ask.prefix.empty ( ) && ask.owner.empty ( ) ) {

		made.code.suggesting = false;

		return;

	}

	suggesting_find ( made.code.index, doc, ask, made.code.suggested );
	made.code.ask = ask;
	made.code.pick = 0;
	made.code.popup_first = 0;
	made.code.suggesting = !made.code.suggested.empty ( );

}

void workshop::views_code_accept ( shell& made, text_document& doc ) {

	if ( !made.code.suggesting || made.code.pick < 0 || made.code.pick >= made.code.suggested.count ( ) ) {

		made.code.suggesting = false;

		return;

	}

	writing_end_typing ( doc );
	writing_apply ( doc, made.code.ask.from, doc.caret, made.code.suggested [ made.code.pick ].name, false );
	made.code.suggesting = false;
	made.code.reveal = true;

}

void workshop::views_code_index ( shell& made ) {

	if ( made.code.indexed )
		return;

	stock::text sdk;
	stock::text header;
	stock::text module;

	if ( code::build_sdk_folder ( sdk ) )
		header = stock::path_join ( sdk, "lathe.h" );

	if ( made.at && made.at->game && !made.at->game->module.empty ( ) )
		module = project_path ( *made.at->game, made.at->game->module );

	suggesting_build ( made.code.index, header, module );
	made.code.indexed = true;
	made.code.colors_version = -1;

}

int32_t workshop::views_code_open ( shell& made, const stock::text& path, int32_t line ) {

	int32_t found = -1;

	for ( int32_t i = 0; i < made.code.docs.count ( ); i++ )
		if ( views_code_same_file ( made.code.docs [ i ].path, path ) )
			found = i;

	if ( found < 0 ) {

		text_document doc;
		stock::text why;

		if ( !writing_load ( doc, path, why ) ) {

			shell_say ( made, why.get ( ) );
			made.status_wrong = true;

			return -1;

		}

		made.code.docs.push ( stock::move ( doc ) );
		found = made.code.docs.count ( ) - 1;

	}

	text_document& doc = made.code.docs [ found ];

	made.code.active = found;
	made.code.suggesting = false;

	if ( line > 0 ) {

		int32_t row = stock::clamp ( line - 1, 0, doc.lines.count ( ) - 1 );

		writing_move ( doc, text_spot { row, writing_indent_of ( doc.lines [ row ] ) }, false );
		made.code.reveal = true;

	}

	return found;

}

bool workshop::views_code_save ( shell& made, int32_t index ) {

	if ( index < 0 || index >= made.code.docs.count ( ) )
		return false;

	text_document& doc = made.code.docs [ index ];
	stock::text why;

	if ( !writing_save ( doc, why ) ) {

		shell_say ( made, why.get ( ) );
		made.status_wrong = true;

		return false;

	}

	shell_say ( made, stock::writer ( ).add ( "saved " ).add ( doc.name ).take ( ).get ( ) );
	made.code.indexed = false;

	return true;

}

void workshop::views_code_close ( shell& made, int32_t index ) {

	if ( index < 0 || index >= made.code.docs.count ( ) )
		return;

	if ( shell_ask_leave ( made, SHELL_LEAVE_FILE, index, stock::text ( ) ) )
		views_code_drop ( made, index );

}

void workshop::views_code_keep ( shell& made, int64_t now ) {

	if ( made.recovery.folder.empty ( ) || now - made.recovery.saved_at < RECOVERING_EVERY )
		return;

	int64_t mark = made.code.docs.count ( );

	made.recovery.saved_at = now;

	for ( int32_t i = 0; i < made.code.docs.count ( ); i++ )
		mark += ( writing_dirty ( made.code.docs [ i ] ) ? made.code.docs [ i ].version + 1 : 0 ) * ( i + 7 );

	if ( mark == made.recovery.mark )
		return;

	made.recovery.mark = mark;

	for ( const text_document& doc : made.code.docs ) {

		if ( writing_dirty ( doc ) )
			recovering_keep ( made.recovery.folder, doc );
		else
			recovering_drop ( made.recovery.folder, doc.path );

	}

}

void workshop::views_code_recovered ( shell& made ) {

	gui::context& ui = made.ui;
	stock::writer said;
	int32_t count = made.recovery.files.count ( );
	int32_t bar = gui::row ( ui, "recovered", made.look.space, made.look.space_small );

	gui::align ( ui, bar, gui::node_align::CENTER );
	ui.nodes [ bar ].fill = gui::tone::BACKGROUND;
	ui.nodes [ bar ].radius = made.look.radius;
	ui.nodes [ bar ].outlined = true;
	gui::icon ( ui, "mark", gui::glyph::WARNING, ICON_SIZE, gui::tone::WARNING );
	said.number ( count ).add ( count == 1 ? " file has changes that were not saved when Lathe last closed: " : " files have changes that were not saved when Lathe last closed: " );

	for ( int32_t i = 0; i < count; i++ )
		said.add ( i == 0 ? "" : ", " ).add ( stock::path_name ( made.recovery.files [ i ].path ) );

	int32_t words = gui::label ( ui, said.get ( ), gui::tone::TEXT );

	gui::grow ( ui, words, 1.0f );
	ui.nodes [ words ].cut_end = true;

	bool restore = gui::button ( ui, "Restore" );
	bool discard = gui::button ( ui, "Discard" );

	gui::end ( ui );

	if ( restore ) {

		for ( const recovered_file& one : made.recovery.files ) {

			views_code_open ( made, one.path, 0 );

			for ( text_document& doc : made.code.docs ) {

				if ( !( stock::path_normalize ( doc.path ) == stock::path_normalize ( one.path ) ) )
					continue;

				writing_select_all ( doc );
				writing_insert ( doc, one.letters, false );
				doc.caret = text_spot ( );
				doc.anchor = doc.caret;

			}

		}

		shell_say ( made, stock::writer ( ).add ( "restored " ).number ( count ).add ( count == 1 ? " file; save it to keep it" : " files; save them to keep them" ).take ( ).get ( ) );
		made.recovery.files.clear ( );

	} else if ( discard ) {

		recovering_clear ( made.recovery.folder );
		made.recovery.files.clear ( );
		shell_say ( made, "the unsaved changes from last time were dropped" );

	}

}

void workshop::views_code_check ( shell& made ) {

	views_code_keep ( made, os::clock_now ( ) );

	code::problems live;

	if ( code::checking_poll ( made.code.check, live ) ) {

		bool still = false;

		for ( const text_document& doc : made.code.docs )
			still = still || ( doc.path == made.code.check.path && writing_dirty ( doc ) );

		if ( still )
			views_code_merge ( made, made.code.check.path, live );

	}

	if ( made.code.active < 0 || made.code.active >= made.code.docs.count ( ) )
		return;

	const text_document& doc = made.code.docs [ made.code.active ];
	int64_t now = os::clock_now ( );

	if ( !( doc.path == made.code.seen_path ) || doc.version != made.code.seen_version ) {

		made.code.seen_path = doc.path;
		made.code.seen_version = doc.version;
		made.code.changed_at = now;

	}

	if ( !writing_dirty ( doc ) ) {

		if ( doc.path == made.code.check_path ) {

			made.errors.problems = made.errors.built;
			made.code.check_path = stock::text ( );
			made.code.check_version = -1;

		}

		return;

	}

	if ( made.check_off || made.code.check_clang.empty ( ) || made.code.check.running || ( doc.path == made.code.check_path && doc.version == made.code.check_version ) || now - made.code.changed_at < CODE_CHECK_PAUSE || !referencing_code_file ( doc.path ) )
		return;

	if ( code::checking_start ( made.code.check, made.code.check_clang, made.code.check_asked, doc.path, writing_text ( doc ), doc.version ) ) {

		made.code.check_path = doc.path;
		made.code.check_version = doc.version;

	}

}

void workshop::views_code_merge ( shell& made, const stock::text& path, const code::problems& live ) {

	code::problems merged;
	stock::text wanted = stock::path_normalize ( path );

	for ( const code::problem& one : made.errors.built.items )
		if ( !( stock::path_normalize ( one.file ) == wanted ) )
			merged.add ( one.level, one.file.get ( ), one.line, one.column, one.message.get ( ) );

	for ( const code::problem& one : live.items )
		merged.add ( one.level, one.file.get ( ), one.line, one.column, one.message.get ( ) );

	made.errors.problems = merged;

	if ( made.errors.picked >= made.errors.problems.items.count ( ) )
		made.errors.picked = -1;

	if ( made.code.hovered_problem >= made.errors.problems.items.count ( ) )
		made.code.hovered_problem = -1;

}

void workshop::views_code_drop ( shell& made, int32_t index ) {

	if ( index < 0 || index >= made.code.docs.count ( ) )
		return;

	recovering_drop ( made.recovery.folder, made.code.docs [ index ].path );
	made.code.docs.remove ( index );
	made.code.suggesting = false;
	made.code.colors_doc = -1;

	if ( made.code.active >= made.code.docs.count ( ) )
		made.code.active = made.code.docs.count ( ) - 1;
	else if ( made.code.active > index )
		made.code.active--;

}

void workshop::views_code_colors ( shell& made ) {

	if ( made.code.active < 0 || made.code.active >= made.code.docs.count ( ) )
		return;

	const text_document& doc = made.code.docs [ made.code.active ];

	if ( made.code.colors_doc == made.code.active && made.code.colors_version == doc.version && made.code.colors.count ( ) == doc.lines.count ( ) )
		return;

	coloring_lines ( doc.lines, &made.code.index.names, made.code.colors );
	made.code.colors_doc = made.code.active;
	made.code.colors_version = doc.version;

}

bool workshop::views_code_same_file ( const stock::text& a, const stock::text& b ) {

	stock::text one = stock::path_normalize ( a );
	stock::text two = stock::path_normalize ( b );

	if ( one.size ( ) != two.size ( ) )
		return false;

	for ( int32_t i = 0; i < one.size ( ); i++ )
		if ( stock::lower ( one [ i ] ) != stock::lower ( two [ i ] ) )
			return false;

	return true;

}

const fonts::face* workshop::views_code_font ( const shell& made, uint32_t& face_id ) {

	face_id = made.code_font ? CODE_FACE : NODES_FACE;

	return made.code_font ? made.code_font : made.font;

}

void workshop::views_code_metrics ( const shell& made, float& advance, float& line ) {

	uint32_t face_id = 0;
	const fonts::face* font = views_code_font ( made, face_id );
	fonts::text_layout measured;
	fonts::text_style style;

	style.size = made.code_paint.text;
	advance = 7.0f;
	line = stock::round ( made.code_paint.text * CODE_LINE / CODE_TEXT );

	if ( !font )
		return;

	fonts::layout_text ( *font, "MMMMMMMMMM", 10, style, measured );

	if ( measured.width > 0.0f )
		advance = measured.width / 10.0f;

}

float workshop::views_code_gutter ( const shell& made, const text_document& doc ) {

	float advance = 0.0f;
	float line = 0.0f;
	int32_t digits = 1;

	views_code_metrics ( made, advance, line );

	for ( int32_t count = doc.lines.count ( ); count >= 10; count /= 10 )
		digits++;

	return static_cast < float > ( stock::max ( digits, 3 ) ) * advance + CODE_MARGIN * 2.0f;

}

workshop::text_spot workshop::views_code_spot ( const shell& made, const text_document& doc, float left, float top, float px, float py ) {

	float advance = 0.0f;
	float line = 0.0f;

	views_code_metrics ( made, advance, line );

	int32_t row = stock::clamp ( static_cast < int32_t > ( stock::floor ( ( py - top + doc.scroll_y ) / line ) ), 0, doc.lines.count ( ) - 1 );
	line_span span;

	views_code_span ( made, doc.lines [ row ], advance, span );

	return text_spot { row, spanning_column ( span, doc.lines [ row ], px - left - CODE_MARGIN + doc.scroll_x ) };

}

void workshop::views_code_span ( const shell& made, const stock::text& line, float advance, line_span& out ) {

	uint32_t face_id = 0;
	const fonts::face* font = views_code_font ( made, face_id );

	spanning_line ( font, made.code_paint.text, advance, line, out );

}

void workshop::views_code_reveal ( shell& made, text_document& doc, float width, float height ) {

	float advance = 0.0f;
	float line = 0.0f;
	float gutter = views_code_gutter ( made, doc );

	line_span span;

	views_code_metrics ( made, advance, line );
	views_code_span ( made, doc.lines [ doc.caret.line ], advance, span );

	float top = static_cast < float > ( doc.caret.line ) * line;
	float across = spanning_x ( span, doc.lines [ doc.caret.line ], doc.caret.column );
	float room = width - gutter - CODE_MARGIN * 2.0f;

	if ( top < doc.scroll_y )
		doc.scroll_y = top;
	else if ( top + line > doc.scroll_y + height )
		doc.scroll_y = top + line - height;

	if ( across < doc.scroll_x )
		doc.scroll_x = stock::max ( 0.0f, across - advance * 4.0f );
	else if ( across > doc.scroll_x + room - advance * 2.0f )
		doc.scroll_x = across - room + advance * 4.0f;

}

void workshop::views_code_copy ( shell& made, text_document& doc, bool cut ) {

	gui::context& ui = made.ui;
	bool selected = writing_selected ( doc );
	stock::text words = selected ? writing_selection ( doc ) : stock::writer ( ).add ( doc.lines [ doc.caret.line ] ).letter ( '\n' ).take ( );

	if ( ui.clipboard.write )
		ui.clipboard.write ( ui.clipboard.given, words );
	else
		made.code_clip = words;

	if ( !cut )
		return;

	if ( selected ) {

		writing_erase ( doc, false, false );

		return;

	}

	int32_t row = doc.caret.line;
	text_spot to = row + 1 < doc.lines.count ( ) ? text_spot { row + 1, 0 } : text_spot { row, doc.lines [ row ].size ( ) };

	writing_end_typing ( doc );
	writing_apply ( doc, text_spot { row, 0 }, to, stock::text ( ), false );

}

void workshop::views_code_middle ( shell& made, text_document& doc ) {

	gui::context& ui = made.ui;
	stock::text words;
	stock::writer plain;

	if ( !ui.clipboard.selection || !ui.clipboard.selection ( ui.clipboard.given, words ) )
		return;

	for ( int32_t i = 0; i < words.size ( ); i++ )
		if ( words [ i ] != '\r' )
			plain.letter ( words [ i ] );

	if ( plain.size ( ) == 0 )
		return;

	writing_end_typing ( doc );
	writing_insert ( doc, stock::text ( plain.get ( ), plain.size ( ) ), false );

}

void workshop::views_code_paste ( shell& made, text_document& doc ) {

	gui::context& ui = made.ui;
	stock::text words;

	if ( !( ui.clipboard.read && ui.clipboard.read ( ui.clipboard.given, words ) ) )
		words = made.code_clip;

	stock::writer plain;

	for ( int32_t i = 0; i < words.size ( ); i++ )
		if ( words [ i ] != '\r' )
			plain.letter ( words [ i ] );

	if ( plain.size ( ) > 0 ) {

		writing_end_typing ( doc );
		writing_insert ( doc, stock::text ( plain.get ( ), plain.size ( ) ), false );

	}

}

void workshop::views_code_popup_box ( const shell& made, const text_document& doc, float* box ) {

	float advance = 0.0f;
	float line = 0.0f;
	float gutter = views_code_gutter ( made, doc );

	views_code_metrics ( made, advance, line );

	const stock::text& here = doc.lines [ stock::clamp ( made.code.ask.from.line, 0, doc.lines.count ( ) - 1 ) ];
	line_span span;

	views_code_span ( made, here, advance, span );

	float across = made.code.box [ 0 ] + gutter + CODE_MARGIN + spanning_x ( span, here, made.code.ask.from.column ) - doc.scroll_x - made.look.space_small;
	float below = made.code.box [ 1 ] + static_cast < float > ( doc.caret.line + 1 ) * line - doc.scroll_y;
	float tall = static_cast < float > ( views_code_popup_rows ( made ) + 1 ) * CODE_POPUP_ROW + made.look.space_small * 3.0f;
	float bottom = made.code.box [ 1 ] + made.code.box [ 3 ];

	box [ 0 ] = stock::clamp ( across, made.code.box [ 0 ], stock::max ( made.code.box [ 0 ], made.code.box [ 0 ] + made.code.box [ 2 ] - CODE_POPUP_WIDTH ) );
	box [ 1 ] = below + tall > bottom && below - line - tall >= made.code.box [ 1 ] ? below - line - tall : below;
	box [ 2 ] = CODE_POPUP_WIDTH;
	box [ 3 ] = tall;

}

int32_t workshop::views_code_popup_rows ( const shell& made ) {

	return stock::min ( made.code.suggested.count ( ), CODE_POPUP_SHOWN );

}

void workshop::views_code_popup_follow ( shell& made ) {

	int32_t rows = views_code_popup_rows ( made );

	if ( made.code.pick < made.code.popup_first )
		made.code.popup_first = made.code.pick;
	else if ( made.code.pick >= made.code.popup_first + rows )
		made.code.popup_first = made.code.pick - rows + 1;

	made.code.popup_first = stock::clamp ( made.code.popup_first, 0, stock::max ( 0, made.code.suggested.count ( ) - rows ) );

}

void workshop::views_code_caliper ( const shell& made, graphics::canvas& paint, const float* box ) {

	if ( !made.font )
		return;

	const gui::theme& look = made.look;
	float top = box [ 1 ] + box [ 3 ] - look.space_small - CODE_POPUP_ROW;
	fonts::text_layout name;
	fonts::text_layout keys;
	fonts::text_style small;

	small.size = look.text;
	fonts::layout_text ( *made.font, CODE_CALIPER, stock::length ( CODE_CALIPER ), small, name );
	fonts::layout_text ( *made.font, CODE_CALIPER_KEYS, stock::length ( CODE_CALIPER_KEYS ), small, keys );
	graphics::canvas_rectangle ( paint, box [ 0 ] + 1.0f, top - look.space_small * 0.5f, box [ 2 ] - 2.0f, 1.0f, gui::style_color ( look, gui::tone::BORDER ) );

	float lift = gui::paint_text_top ( made.ui, look.text, top, CODE_POPUP_ROW, name );
	const float* accent = gui::style_color ( look, gui::tone::ACCENT );

	gui::paint_icon ( made.ui, gui::glyph::RULER, box [ 0 ] + look.space, top + ( CODE_POPUP_ROW - 14.0f ) * 0.5f, 14.0f, accent, paint );
	graphics::canvas_text ( paint, *made.font, made.ui.face, look.text, name, box [ 0 ] + look.space * 2.0f + 14.0f, lift, accent );
	graphics::canvas_text ( paint, *made.font, made.ui.face, look.text, keys, box [ 0 ] + box [ 2 ] - look.space - stock::ceil ( keys.width ), lift, gui::style_color ( look, gui::tone::TEXT_DIM ) );

}

stock::text workshop::views_code_spaces ( const stock::text& line, int32_t from, int32_t to, int32_t visual ) {

	stock::writer out;
	int32_t column = visual;

	for ( int32_t i = from; i < to && i < line.size ( ); i++ ) {

		uint8_t code = static_cast < uint8_t > ( line [ i ] );

		if ( line [ i ] == '\t' ) {

			int32_t next = ( column / WRITING_TAB_WIDTH + 1 ) * WRITING_TAB_WIDTH;

			while ( column < next ) {

				out.letter ( ' ' );
				column++;

			}

			continue;

		}

		out.letter ( line [ i ] );

		if ( ( code & 0xC0u ) != 0x80u )
			column++;

	}

	return stock::text ( out.get ( ), out.size ( ) );

}

void workshop::views_code_text ( graphics::canvas& paint, const fonts::face& font, uint32_t face_id, float text, const char* letters, int32_t size, float x, float y, const float* color ) {

	if ( size <= 0 )
		return;

	fonts::text_layout made;
	fonts::text_style style;

	style.size = text;
	fonts::layout_text ( font, letters, size, style, made );
	graphics::canvas_text ( paint, font, face_id, text, made, x, y, color );

}

void workshop::views_code_squiggle ( graphics::canvas& paint, float x0, float x1, float y, const float* color ) {

	float step = 2.0f;
	bool up = true;

	for ( float x = x0; x < x1; x += step ) {

		float next = stock::min ( x + step, x1 );

		graphics::canvas_line ( paint, x, up ? y : y + 1.5f, next, up ? y + 1.5f : y, 1.0f, color );
		up = !up;

	}

}

void workshop::views_code_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );

	if ( made.code.active < 0 || made.code.active >= made.code.docs.count ( ) || width <= 0.0f || height <= 0.0f )
		return;

	text_document& doc = made.code.docs [ made.code.active ];
	code_sheet on;

	on.font = views_code_font ( made, on.face );

	if ( !on.font )
		return;

	views_code_index ( made );
	views_code_colors ( made );
	views_code_metrics ( made, on.advance, on.line );

	const gui::theme& look = made.look;
	fonts::text_layout probe;
	fonts::text_style style;

	style.size = made.code_paint.text;
	fonts::layout_text ( *on.font, "M", 1, style, probe );
	on.x = x;
	on.y = y;
	on.width = width;
	on.height = height;
	on.gutter = views_code_gutter ( made, doc );
	on.left = x + on.gutter + CODE_MARGIN - doc.scroll_x;
	on.letter_height = probe.line_height;
	on.lift = stock::round ( ( on.line - probe.line_height ) * 0.5f );
	on.first = stock::max ( 0, static_cast < int32_t > ( doc.scroll_y / on.line ) );
	on.last = stock::min ( doc.lines.count ( ) - 1, on.first + static_cast < int32_t > ( height / on.line ) + 1 );

	const float* raised = gui::style_color ( look, gui::tone::RAISED );
	const float soft [ 4 ] = { raised [ 0 ], raised [ 1 ], raised [ 2 ], 0.7f };
	float caret_top = y + static_cast < float > ( doc.caret.line ) * on.line - doc.scroll_y;

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( look, gui::tone::BACKGROUND ) );
	graphics::canvas_clip_push ( paint, x, y, width, height );
	graphics::canvas_rectangle ( paint, x, caret_top, width, on.line, soft );
	views_code_draw_lines ( made, doc, on, paint );
	views_code_draw_problems ( made, doc, on, paint );

	if ( made.ui.focus != 0 && made.ui.focus == made.code.editor ) {

		line_span span;

		views_code_span ( made, doc.lines [ doc.caret.line ], on.advance, span );

		float caret_x = on.left + spanning_x ( span, doc.lines [ doc.caret.line ], doc.caret.column );

		graphics::canvas_rectangle ( paint, caret_x, caret_top + 1.0f, CODE_CARET, on.line - 2.0f, gui::style_color ( look, gui::tone::TEXT ) );

	}

	views_code_draw_numbers ( made, doc, on, paint );

	if ( made.code.suggesting && !made.code.suggested.empty ( ) )
		views_code_draw_suggestions ( made, doc, on, paint );

	if ( made.code.hovered_problem >= 0 && made.code.hovered_problem < made.errors.problems.items.count ( ) && made.font )
		views_code_draw_hint ( made, on, paint );

	graphics::canvas_clip_pop ( paint );

}

void workshop::views_code_draw_lines ( const shell& made, const text_document& doc, const code_sheet& on, graphics::canvas& paint ) {

	text_spot from;
	text_spot to;

	writing_range ( doc, from, to );

	for ( int32_t row = on.first; row <= on.last; row++ ) {

		const stock::text& here = doc.lines [ row ];
		float top = on.y + static_cast < float > ( row ) * on.line - doc.scroll_y;
		line_span span;

		views_code_span ( made, here, on.advance, span );

		if ( writing_selected ( doc ) && row >= from.line && row <= to.line ) {

			int32_t start = row == from.line ? from.column : 0;
			int32_t end = row == to.line ? to.column : here.size ( );
			const float* soft = gui::style_color ( made.look, gui::tone::ACCENT_SOFT );
			stock::list < fonts::text_strip > strips;

			spanning_strips ( span, here, start, end, strips );

			for ( const fonts::text_strip& strip : strips )
				graphics::canvas_rectangle ( paint, on.left + strip.from, top, strip.to - strip.from, on.line, soft );

			if ( row < to.line ) {

				float ending = span.plain ? spanning_x ( span, here, here.size ( ) ) : span.layout.width;

				graphics::canvas_rectangle ( paint, on.left + ending, top, on.advance * 0.5f, on.line, soft );

			}

		}

		if ( row >= made.code.colors.count ( ) )
			continue;

		for ( const code_run& run : made.code.colors [ row ].runs ) {

			int32_t visual = writing_visual ( here, run.from );
			stock::text shown = views_code_spaces ( here, run.from, run.to, visual );
			float color [ 4 ] = { };
			bool blank = true;

			views_coding_color ( made, run.tone, color );

			if ( !span.plain ) {

				fonts::text_layout part;

				spanning_part ( span, run.from, run.to, part );
				graphics::canvas_text ( paint, *on.font, on.face, made.code_paint.text, part, on.left, top + on.lift, color );

				continue;

			}

			for ( int32_t i = 0; blank && i < shown.size ( ); i++ )
				blank = shown [ i ] == ' ';

			if ( !blank )
				views_code_text ( paint, *on.font, on.face, made.code_paint.text, shown.get ( ), shown.size ( ), on.left + static_cast < float > ( visual ) * on.advance, top + on.lift, color );

		}

	}

}

void workshop::views_code_draw_problems ( const shell& made, const text_document& doc, const code_sheet& on, graphics::canvas& paint ) {

	for ( const code::problem& one : made.errors.problems.items ) {

		int32_t row = one.line - 1;

		if ( !views_code_same_file ( one.file, doc.path ) || row < on.first || row > on.last )
			continue;

		const stock::text& here = doc.lines [ row ];
		int32_t start = stock::clamp ( one.column - 1, 0, here.size ( ) );
		int32_t end = start;

		while ( end < here.size ( ) && writing_word_letter ( here [ end ] ) )
			end++;

		line_span span;

		views_code_span ( made, here, on.advance, span );

		float ends [ 2 ] = { spanning_x ( span, here, start ), spanning_x ( span, here, end ) };
		float x0 = on.left + stock::min ( ends [ 0 ], ends [ 1 ] );
		float x1 = on.left + stock::max ( ends [ 0 ], ends [ 1 ] );
		gui::tone ink = one.level == code::problem_level::ERROR ? gui::tone::DANGER : one.level == code::problem_level::WARNING ? gui::tone::WARNING : gui::tone::TEXT_DIM;

		views_code_squiggle ( paint, x0, stock::max ( x1, x0 + on.advance ), on.y + static_cast < float > ( row + 1 ) * on.line - doc.scroll_y - 3.0f, gui::style_color ( made.look, ink ) );

	}

}

void workshop::views_code_draw_numbers ( const shell& made, const text_document& doc, const code_sheet& on, graphics::canvas& paint ) {

	graphics::canvas_rectangle ( paint, on.x, on.y, on.gutter, on.height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );
	graphics::canvas_rectangle ( paint, on.x + on.gutter - 1.0f, on.y, 1.0f, on.height, gui::style_color ( made.look, gui::tone::BORDER ) );

	for ( int32_t row = on.first; row <= on.last; row++ ) {

		stock::writer number;

		number.number ( row + 1 );

		float x = on.x + on.gutter - CODE_MARGIN - static_cast < float > ( number.size ( ) ) * on.advance;
		float top = on.y + static_cast < float > ( row ) * on.line - doc.scroll_y;

		views_code_text ( paint, *on.font, on.face, made.code_paint.text, number.get ( ), number.size ( ), x, top + on.lift, gui::style_color ( made.look, row == doc.caret.line ? gui::tone::TEXT : gui::tone::TEXT_DIM ) );

	}

}

void workshop::views_code_draw_suggestions ( shell& made, text_document& doc, const code_sheet& on, graphics::canvas& paint ) {

	const gui::theme& look = made.look;
	float box [ 4 ] = { };

	views_code_popup_box ( made, doc, box );
	graphics::canvas_rounded ( paint, box [ 0 ], box [ 1 ], box [ 2 ], box [ 3 ], look.radius, gui::style_color ( look, gui::tone::RAISED ) );
	graphics::canvas_frame ( paint, box [ 0 ], box [ 1 ], box [ 2 ], box [ 3 ], look.radius, 1.0f, gui::style_color ( look, gui::tone::BORDER ) );

	for ( int32_t row = 0; row < views_code_popup_rows ( made ); row++ ) {

		int32_t i = made.code.popup_first + row;

		if ( i >= made.code.suggested.count ( ) )
			break;

		const suggestion& one = made.code.suggested [ i ];
		suggestion_mark mark = views_code_mark ( one );
		float top = box [ 1 ] + look.space_small + static_cast < float > ( row ) * CODE_POPUP_ROW;
		float words_top = top + stock::round ( ( CODE_POPUP_ROW - on.letter_height ) * 0.5f );
		float color [ 4 ] = { };

		views_coding_color ( made, mark.tone, color );

		if ( i == made.code.pick )
			graphics::canvas_rounded ( paint, box [ 0 ] + 2.0f, top, box [ 2 ] - 4.0f, CODE_POPUP_ROW, look.radius, gui::style_color ( look, gui::tone::ACCENT_SOFT ) );

		gui::paint_icon ( made.ui, mark.shape, box [ 0 ] + look.space, top + ( CODE_POPUP_ROW - CODE_POPUP_ICON ) * 0.5f, CODE_POPUP_ICON, color, paint );
		views_code_text ( paint, *on.font, on.face, made.code_paint.text, one.name.get ( ), one.name.size ( ), box [ 0 ] + look.space * 2.0f + CODE_POPUP_ICON, words_top, gui::style_color ( look, gui::tone::TEXT ) );

		float name_end = box [ 0 ] + look.space * 3.0f + CODE_POPUP_ICON + static_cast < float > ( one.name.size ( ) ) * on.advance;
		int32_t room = static_cast < int32_t > ( ( box [ 0 ] + box [ 2 ] - look.space - name_end ) / on.advance );

		if ( one.detail.empty ( ) || room <= 4 )
			continue;

		stock::text detail = one.detail.size ( ) > room ? stock::writer ( ).add ( one.detail.part ( 0, room - 3 ) ).add ( "..." ).take ( ) : one.detail;
		float detail_x = box [ 0 ] + box [ 2 ] - look.space - static_cast < float > ( detail.size ( ) ) * on.advance;

		views_code_text ( paint, *on.font, on.face, made.code_paint.text, detail.get ( ), detail.size ( ), detail_x, words_top, gui::style_color ( look, gui::tone::TEXT_DIM ) );

	}

	views_code_caliper ( made, paint, box );

}

workshop::suggestion_mark workshop::views_code_mark ( const suggestion& one ) {

	switch ( one.kind ) {

		case suggestion_kind::KEYWORD:
			return { code_tone::KEYWORD, gui::glyph::KEYS };

		case suggestion_kind::TYPE:
			return { one.detail == "enum" ? code_tone::ENUM : code_tone::TYPE, gui::glyph::BOX };

		case suggestion_kind::FUNCTION:
			return { code_tone::FUNCTION, gui::glyph::CODE };

		case suggestion_kind::FIELD:
			return { code_tone::FIELD, gui::glyph::ENTITY };

		case suggestion_kind::VALUE:
			return { code_tone::ENUM, gui::glyph::LIST };

		case suggestion_kind::SPACE:
			return { code_tone::NAMESPACE, gui::glyph::TEXT_FILE };

		default:
			return { code_tone::PLAIN, gui::glyph::TEXT_FILE };

	}

}

void workshop::views_code_draw_hint ( const shell& made, const code_sheet& on, graphics::canvas& paint ) {

	const gui::theme& look = made.look;
	const code::problem& one = made.errors.problems.items [ made.code.hovered_problem ];
	fonts::text_layout said;
	fonts::text_style small;

	small.size = look.text;
	fonts::layout_text ( *made.font, one.message.get ( ), one.message.size ( ), small, said );

	float width = said.width + look.space * 2.0f;
	float height = said.line_height + look.space * 2.0f;
	float x = stock::clamp ( made.ui.pointer.x, on.x, stock::max ( on.x, on.x + on.width - width ) );
	float y = made.ui.pointer.y + on.line;

	graphics::canvas_rounded ( paint, x, y, width, height, look.radius, gui::style_color ( look, gui::tone::RAISED ) );
	graphics::canvas_frame ( paint, x, y, width, height, look.radius, 1.0f, gui::style_color ( look, gui::tone::BORDER ) );
	graphics::canvas_text ( paint, *made.font, made.ui.face, look.text, said, x + look.space, y + look.space, gui::style_color ( look, gui::tone::TEXT ) );

}