#include "tests/gui_tests/gui_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/number/number.h"
#include "gui/widgets/viewport/viewport.h"
#include "gui/widgets/slider/slider.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/tab/tab.h"
#include "gui/widgets/grip/grip.h"
#include "gui/widgets/menu/menu.h"
#include "gui/widgets/tile/tile.h"
#include "image/png/png.h"
#include "gui/audit/audit.h"
#include "gui/widgets/floating/floating.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "gui/paint/paint.h"
#include "gui/strokes/strokes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "gui/layout/layout.h"
#include "graphics/offscreen/offscreen.h"
#include "fonts/builtin/pixel/pixel.h"
#include "gpu/device/device.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool tests::gui_picture_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	gui_picture& picture = *static_cast < gui_picture* > ( given );

	gui::paint_all ( *picture.ui, paint );

	return true;

}

bool tests::gui_frame ( gui::context& ui, const gui::theme& look, const fonts::face* font, float x, float y, bool down ) {

	gui::pointer_state pointer;

	pointer.x = x;
	pointer.y = y;
	pointer.down = down;
	pointer.inside = x >= 0.0f;
	gui::nodes_begin ( ui, look, font, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, pointer );

	int32_t holder = gui::panel ( ui, "holder", gui::tone::PANEL, 8.0f, 8.0f );

	gui::size ( ui, holder, 200.0f, 0.0f );
	gui::label ( ui, "Lathe" );

	bool clicked = gui::button ( ui, "Play" );

	gui::end ( ui );
	gui::nodes_end ( ui );

	return clicked;

}

void tests::gui_lays_out_rows_and_columns ( check& report ) {

	gui::context ui;
	gui::theme look = gui::style_dark ( );
	gui::pointer_state nowhere;

	gui::nodes_begin ( ui, look, nullptr, 400.0f, 300.0f, nowhere );

	int32_t side = gui::panel ( ui, "side", gui::tone::PANEL, 4.0f, 8.0f );

	gui::size ( ui, side, 120.0f, 0.0f );

	int32_t a = gui::column ( ui, "a" );

	gui::size ( ui, a, 100.0f, 20.0f );
	gui::end ( ui );

	int32_t b = gui::column ( ui, "b" );

	gui::size ( ui, b, 50.0f, 30.0f );
	gui::end ( ui );
	gui::end ( ui );

	int32_t bar = gui::row ( ui, "bar", 10.0f, 0.0f );

	gui::size ( ui, bar, 300.0f, 40.0f );

	int32_t left = gui::space ( ui, "left", 1.0f );
	int32_t middle = gui::column ( ui, "middle" );

	gui::size ( ui, middle, 50.0f, 0.0f );
	gui::end ( ui );

	int32_t right = gui::space ( ui, "right", 2.0f );

	gui::end ( ui );
	gui::nodes_end ( ui );

	const gui::node& s = ui.nodes [ side ];
	const gui::node& first = ui.nodes [ a ];
	const gui::node& second = ui.nodes [ b ];

	report.expect ( s.x == 0.0f && s.y == 0.0f && s.width == 120.0f && s.height == 70.0f, "a padded column fits its children and keeps its fixed width" );
	report.expect ( first.x == 8.0f && first.y == 8.0f && first.width == 100.0f && first.height == 20.0f, "the first child sits inside the padding" );
	report.expect ( second.x == 8.0f && second.y == 32.0f && second.width == 50.0f && second.height == 30.0f, "the next one follows after the gap" );

	const gui::node& l = ui.nodes [ left ];
	const gui::node& m = ui.nodes [ middle ];
	const gui::node& r = ui.nodes [ right ];

	report.expect ( l.x == 0.0f && l.width == 77.0f && m.x == 87.0f && m.width == 50.0f && r.x == 147.0f && r.width == 153.0f, "free room is shared by weight, in whole pixels, with nothing lost" );
	report.expect ( ui.nodes [ bar ].y == 70.0f && l.height == 40.0f && m.height == 40.0f, "children stretch across their row" );

	bool whole = true;

	for ( const gui::node& one : ui.nodes )
		whole = whole && one.x == stock::round ( one.x ) && one.y == stock::round ( one.y ) && one.width == stock::round ( one.width ) && one.height == stock::round ( one.height );

	report.expect ( whole, "every node lands on whole pixels" );

}

void tests::gui_buttons_click_once ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;
	gui::context ui;
	gui::theme look = gui::style_dark ( );

	if ( !report.expect ( fonts::pixel_font_open ( bytes, font ), "the pixel font opens" ) )
		return;

	gui_frame ( ui, look, &font, -1.0f, -1.0f, false );

	const gui::node* play = nullptr;

	for ( const gui::node& one : ui.nodes )
		if ( one.kind == gui::node_kind::BUTTON )
			play = &one;

	if ( !report.expect ( play && play->width > 16.0f && play->height == look.control_height, "the button is laid out to its text and the theme's height" ) )
		return;

	float x = play->x + play->width * 0.5f;
	float y = play->y + play->height * 0.5f;
	int32_t clicks = 0;

	clicks += gui_frame ( ui, look, &font, x, y, false ) ? 1 : 0;

	bool hovered = false;

	for ( const gui::node& one : ui.nodes )
		hovered = hovered || ( one.kind == gui::node_kind::BUTTON && one.hovered );

	clicks += gui_frame ( ui, look, &font, x, y, true ) ? 1 : 0;

	bool pressed = false;

	for ( const gui::node& one : ui.nodes )
		pressed = pressed || ( one.kind == gui::node_kind::BUTTON && one.pressed );

	report.expect ( hovered && pressed && clicks == 0, "the pointer over it hovers, and pressing does not click yet" );

	int32_t released = gui_frame ( ui, look, &font, x, y, false ) ? 1 : 0;

	clicks += released;
	clicks += gui_frame ( ui, look, &font, x, y, false ) ? 1 : 0;
	report.expect ( released == 1 && clicks == 1, "releasing over it clicks once" );

	gui_frame ( ui, look, &font, 300.0f, 150.0f, true );
	gui_frame ( ui, look, &font, x, y, true );
	report.expect ( !gui_frame ( ui, look, &font, x, y, false ), "a press that started elsewhere does not click" );

	gui_frame ( ui, look, &font, x, y, true );
	report.expect ( !gui_frame ( ui, look, &font, 300.0f, 150.0f, false ), "and releasing away from it does not click" );

}

void tests::gui_ids_follow_keys ( check& report ) {

	gui::context ui;
	gui::theme look = gui::style_dark ( );
	gui::pointer_state nowhere;
	uint64_t first [ 3 ] = { };
	uint64_t second [ 3 ] = { };

	gui::nodes_begin ( ui, look, nullptr, 100.0f, 100.0f, nowhere );
	first [ 0 ] = ui.nodes [ gui::label ( ui, "alpha" ) ].id;
	first [ 1 ] = ui.nodes [ gui::label ( ui, "beta" ) ].id;
	first [ 2 ] = ui.nodes [ gui::label ( ui, "beta", gui::tone::TEXT, 1 ) ].id;
	gui::nodes_end ( ui );

	gui::nodes_begin ( ui, look, nullptr, 100.0f, 100.0f, nowhere );
	second [ 1 ] = ui.nodes [ gui::label ( ui, "beta" ) ].id;
	second [ 0 ] = ui.nodes [ gui::label ( ui, "alpha" ) ].id;
	gui::row ( ui, "group" );
	second [ 2 ] = ui.nodes [ gui::label ( ui, "alpha" ) ].id;
	gui::end ( ui );
	gui::nodes_end ( ui );

	report.expect ( first [ 0 ] != 0 && first [ 0 ] != first [ 1 ] && first [ 0 ] == second [ 0 ] && first [ 1 ] == second [ 1 ], "a node keeps its id when the order changes" );
	report.expect ( first [ 1 ] != first [ 2 ], "the same key with another index is another node" );
	report.expect ( second [ 2 ] != second [ 0 ], "the same key under another parent is another node" );

}

void tests::gui_paints_on_the_reference ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	stock::list < uint8_t > bytes;
	fonts::face font;
	gui::context ui;
	gui::theme look = gui::style_dark ( );
	gui_picture picture;
	stock::list < uint8_t > pixels;
	stock::text why;
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	fonts::pixel_font_open ( bytes, font );
	gui_frame ( ui, look, &font, -1.0f, -1.0f, false );
	gui_frame ( ui, look, &font, -1.0f, -1.0f, false );
	picture.ui = &ui;

	bool drawn = graphics::offscreen_draw ( on, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, clear, gui_picture_fill, &picture, pixels, why );

	gpu::device_close ( on );

	if ( !report.expect ( drawn, drawn ? "the interface draws on the reference" : why.get ( ) ) )
		return;

	auto near = [ & ] ( int32_t x, int32_t y, gui::tone which ) {

		const float* want = gui::style_color ( look, which );
		const uint8_t* at = pixels.data ( ) + ( static_cast < int64_t > ( y ) * GUI_TEST_WIDTH + x ) * 4;
		bool close = true;

		for ( int32_t c = 0; c < 3; c++ )
			close = close && stock::abs ( static_cast < float > ( at [ c ] ) / 255.0f - want [ c ] ) < 0.03f;

		return close;

	};

	const gui::node* play = nullptr;

	for ( const gui::node& one : ui.nodes )
		if ( one.kind == gui::node_kind::BUTTON )
			play = &one;

	int32_t lit = 0;

	for ( int32_t y = 8; y < 24; y++ )
		for ( int32_t x = 8; x < 60; x++ )
			lit += pixels [ ( y * GUI_TEST_WIDTH + x ) * 4 ] > 160 ? 1 : 0;

	report.expect ( near ( 300, 150, gui::tone::BACKGROUND ), "the background takes the theme's color" );
	report.expect ( near ( 196, 40, gui::tone::PANEL ), "the panel takes its own" );
	report.expect ( play && near ( static_cast < int32_t > ( play->x ) + 2, static_cast < int32_t > ( play->y + play->height * 0.5f ), gui::tone::CONTROL ), "the button is drawn as a control" );
	report.expect ( lit > 20, "the label's text is drawn in light pixels" );

}

void tests::gui_drawn_icons_sit_in_the_middle ( check& report ) {

	for ( int32_t first = 0; first < STROKES_COUNT; first++ ) {

		gui::glyph shape = gui::strokes_table [ first ].shape;
		float least [ 2 ] = { 16.0f, 16.0f };
		float most [ 2 ] = { 0.0f, 0.0f };

		if ( first > 0 && gui::strokes_table [ first - 1 ].shape == shape )
			continue;

		for ( int32_t i = first; i < STROKES_COUNT && gui::strokes_table [ i ].shape == shape; i++ ) {

			const gui::stroke& one = gui::strokes_table [ i ];

			for ( int32_t axis = 0; axis < 2; axis++ ) {

				float round = one.kind == gui::stroke_kind::DOT ? one.at [ 2 ] : 0.0f;
				float past = one.kind == gui::stroke_kind::PATH ? 0.0f : one.kind == gui::stroke_kind::DOT ? round : one.at [ 2 + axis ];

				least [ axis ] = stock::min ( least [ axis ], one.at [ axis ] - round );
				most [ axis ] = stock::max ( most [ axis ], one.at [ axis ] + past );

				for ( int32_t point = 1; point < one.points; point++ ) {

					least [ axis ] = stock::min ( least [ axis ], one.at [ point * 2 + axis ] );
					most [ axis ] = stock::max ( most [ axis ], one.at [ point * 2 + axis ] );

				}

			}

		}

		stock::writer named;

		named.add ( "icon " ).number ( static_cast < int32_t > ( shape ) ).add ( " is centered within half a pixel at 16 pixels" );
		report.expect ( stock::abs ( least [ 0 ] + most [ 0 ] - 16.0f ) <= 1.01f && stock::abs ( least [ 1 ] + most [ 1 ] - 16.0f ) <= 1.01f && least [ 0 ] >= 0.5f && least [ 1 ] >= 0.5f && most [ 0 ] <= 15.5f && most [ 1 ] <= 15.5f, named.get ( ) );

	}

}

void tests::gui_every_icon_has_a_picture_of_its_own ( check& report ) {

	const gui::glyph painted [ ] = { gui::glyph::LOGO, gui::glyph::MINIMIZE, gui::glyph::MAXIMIZE, gui::glyph::RESTORE, gui::glyph::CLOSE_WINDOW, gui::glyph::BLANK, gui::glyph::SOURCE };
	bool drawn [ ICON_GLYPHS ] = { };
	bool within = true;

	for ( const gui::stroke& one : gui::strokes_table ) {

		int32_t at = static_cast < int32_t > ( one.shape );

		within = within && at < ICON_GLYPHS;

		if ( at < ICON_GLYPHS )
			drawn [ at ] = true;

	}

	report.expect ( within, "ICON_GLYPHS counts every drawn icon" );

	for ( gui::glyph one : painted )
		drawn [ static_cast < int32_t > ( one ) ] = true;

	for ( int32_t i = 0; i < ICON_ROWS; i++ ) {

		const gui::icon_row& one = gui::icon_rows [ i ];

		report.expect ( one.code != 0u && ( i == 0 || one.shape > gui::icon_rows [ i - 1 ].shape ), stock::writer ( ).add ( "icon " ).number ( static_cast < int32_t > ( one.shape ) ).add ( " has one letter, listed in order" ).get ( ) );

		for ( int32_t j = 0; j < i; j++ )
			report.expect ( gui::icon_rows [ j ].code != one.code || ( one.shape == gui::glyph::SPHERE && gui::icon_rows [ j ].shape == gui::glyph::CIRCLE ), stock::writer ( ).add ( "icon " ).number ( static_cast < int32_t > ( one.shape ) ).add ( " shares its letter with no other" ).get ( ) );

	}

	for ( int32_t i = 0; i < ICON_GLYPHS; i++ )
		report.expect ( drawn [ i ] || gui::icon_code ( static_cast < gui::glyph > ( i ) ) != 0u, stock::writer ( ).add ( "icon " ).number ( i ).add ( " has a letter or is drawn" ).get ( ) );

	report.expect ( gui::icon_code ( gui::glyph::PIN ) == 0xE718u && gui::icon_code ( gui::glyph::ERROR ) == 0xEA39u && gui::icon_code ( gui::glyph::INFO ) == 0xE946u, "the pin, the error and the note have their letters" );
	report.expect ( gui::icon_code ( gui::glyph::BRUSH ) == 0u && gui::icon_code ( gui::glyph::ERASER ) == 0u && gui::icon_code ( gui::glyph::BUCKET ) == 0u, "the brush, the eraser and the bucket are drawn" );

}

gui::field_end tests::gui_field_frame ( gui::context& ui, const gui::theme& look, const fonts::face* font, bool over, bool down, const gui::keyboard_state& keys, const char* shown, stock::text& out ) {

	gui::pointer_state pointer;

	pointer.x = over ? 40.0f : 300.0f;
	pointer.y = over ? 14.0f : 150.0f;
	pointer.down = down;
	pointer.inside = true;
	ui.keys = keys;
	gui::nodes_begin ( ui, look, font, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, pointer );

	int32_t holder = gui::row ( ui, "holder" );

	gui::size ( ui, holder, 200.0f, 0.0f );

	gui::field_end how = gui::text_field ( ui, "name", shown, out );

	gui::end ( ui );
	gui::nodes_end ( ui );

	return how;

}

void tests::gui_fields_edit_and_commit ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;
	gui::context ui;
	gui::theme look = gui::style_dark ( );
	gui::keyboard_state none;
	stock::text out;

	fonts::pixel_font_open ( bytes, font );
	gui_field_frame ( ui, look, &font, false, false, none, "abc", out );
	gui_field_frame ( ui, look, &font, true, false, none, "abc", out );
	gui_field_frame ( ui, look, &font, true, true, none, "abc", out );
	gui_field_frame ( ui, look, &font, true, false, none, "abc", out );
	report.expect ( ui.focus != 0 && ui.editing == "abc" && ui.caret == 3, "a click focuses the field with its text and the caret at the end" );

	auto step = [ & ] ( gui::keyboard_state keys ) {

		return gui_field_frame ( ui, look, &font, true, false, keys, "abc", out );

	};

	gui::keyboard_state typed;
	gui::keyboard_state left;
	gui::keyboard_state back;
	gui::keyboard_state home;
	gui::keyboard_state wide;
	gui::keyboard_state enter;

	typed.typed = stock::text ( "d" );
	left.left = true;
	back.backspace = true;
	home.home = true;
	wide.typed = stock::text ( "\xC3\xA9" );
	enter.enter = true;
	step ( typed );
	step ( left );
	step ( back );
	report.expect ( ui.editing == "abd" && ui.caret == 2, "typing, moving and erasing edit at the caret" );
	step ( home );
	step ( wide );
	report.expect ( ui.editing == "\xC3\xA9" "abd" && ui.caret == 2, "a character of two bytes goes in whole" );
	step ( back );
	report.expect ( ui.editing == "abd" && ui.caret == 0, "and comes out whole" );
	report.expect ( step ( enter ) == gui::field_end::ENTERED && out == "abd" && ui.focus == 0, "Enter ends the field as entered, with its text" );

	gui::keyboard_state escape;

	escape.escape = true;
	gui_field_frame ( ui, look, &font, true, true, none, "abc", out );
	gui_field_frame ( ui, look, &font, true, false, none, "abc", out );
	step ( typed );
	out = stock::text ( "untouched" );
	report.expect ( step ( escape ) == gui::field_end::CANCELED && ui.focus == 0 && out == "untouched", "Escape ends it as canceled and gives no text" );

	gui_field_frame ( ui, look, &font, true, true, none, "abc", out );
	gui_field_frame ( ui, look, &font, true, false, none, "abc", out );
	step ( typed );
	report.expect ( gui_field_frame ( ui, look, &font, false, true, none, "abc", out ) == gui::field_end::LEFT && out == "abcd", "clicking elsewhere ends it as left, with what was typed" );

}

bool tests::gui_clip_read ( void* given, stock::text& out ) {

	gui_clip_bench& bench = *static_cast < gui_clip_bench* > ( given );

	bench.reads++;
	out = bench.held;

	return true;

}

bool tests::gui_clip_write ( void* given, const stock::text& words ) {

	gui_clip_bench& bench = *static_cast < gui_clip_bench* > ( given );

	bench.writes++;
	bench.held = words;

	return true;

}

bool tests::gui_clip_select ( void* given, const stock::text& words ) {

	gui_clip_bench& bench = *static_cast < gui_clip_bench* > ( given );

	bench.shares++;
	bench.shared = words;

	return true;

}

bool tests::gui_clip_selection ( void* given, stock::text& out ) {

	gui_clip_bench& bench = *static_cast < gui_clip_bench* > ( given );

	out = bench.picked;

	return !out.empty ( );

}

bool tests::gui_field_middle ( gui::context& ui, const gui::theme& look, const fonts::face* font, const char* shown, stock::text& out ) {

	gui::pointer_state pointer;

	pointer.x = 40.0f;
	pointer.y = 14.0f;
	pointer.inside = true;
	pointer.middle = true;
	ui.keys = gui::keyboard_state ( );
	gui::nodes_begin ( ui, look, font, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, pointer );

	int32_t holder = gui::row ( ui, "holder" );

	gui::size ( ui, holder, 200.0f, 0.0f );

	bool committed = gui::field_kept ( gui::text_field ( ui, "name", shown, out ) );

	gui::end ( ui );
	gui::nodes_end ( ui );

	return committed;

}

void tests::gui_fields_share_their_selection_and_paste_it_on_a_middle_click ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;
	gui::context ui;
	gui::theme look = gui::style_dark ( );
	gui::keyboard_state none;
	gui::keyboard_state all;
	gui::keyboard_state left;
	gui::keyboard_state end;
	gui::keyboard_state enter;
	gui_clip_bench clip;
	stock::text out;

	fonts::pixel_font_open ( bytes, font );
	all.chord = stock::text ( "Ctrl+A" );
	left.left = true;
	end.end = true;
	enter.enter = true;
	gui_field_frame ( ui, look, &font, true, false, none, "hello world", out );
	gui_field_frame ( ui, look, &font, true, false, none, "hello world", out );
	gui_field_middle ( ui, look, &font, "hello world", out );
	report.expect ( ui.focus != 0 && ui.editing == "hello world", "without a selection to paste, a middle click only puts the caret in the field" );
	gui_field_keys ( ui, look, &font, enter, false, false, out );
	ui.clipboard.select = gui_clip_select;
	ui.clipboard.selection = gui_clip_selection;
	ui.clipboard.given = &clip;
	gui_field_frame ( ui, look, &font, true, true, none, "hello world", out );
	gui_field_frame ( ui, look, &font, true, false, none, "hello world", out );
	gui_field_keys ( ui, look, &font, all, false, true, out );
	report.expect ( clip.shares == 1 && clip.shared == "hello world", "selecting text shares it as the selection other programs paste with a middle click" );
	gui_field_keys ( ui, look, &font, none, false, false, out );
	report.same ( clip.shares, 1, "a selection that stays the same is shared once" );
	gui_field_keys ( ui, look, &font, left, true, false, out );
	report.expect ( clip.shares == 2 && clip.shared == "hello worl", "and again as it changes" );
	gui_field_keys ( ui, look, &font, end, false, false, out );
	clip.picked = stock::text ( "picked\nwords" );
	gui_field_middle ( ui, look, &font, "hello world", out );
	report.expect ( ui.editing == "hello worldpicked words" && ui.caret == 23 && ui.anchor < 0, "a middle click pastes the shared selection at the caret, on one line" );
	report.same ( clip.held, "", "the clipboard itself is left alone" );
	gui_field_keys ( ui, look, &font, enter, false, false, out );
	report.expect ( ui.focus == 0 && out == "hello worldpicked words", "enter commits it" );
	clip.picked = stock::text ( "more" );
	gui_field_middle ( ui, look, &font, "hello world", out );
	report.expect ( ui.focus != 0 && ui.editing == "hello worldmore", "a middle click on a field without focus focuses it and pastes at its end" );

}

bool tests::gui_field_keys ( gui::context& ui, const gui::theme& look, const fonts::face* font, const gui::keyboard_state& keys, bool shift, bool control, stock::text& out ) {

	gui::pointer_state pointer;

	pointer.x = 40.0f;
	pointer.y = 14.0f;
	pointer.inside = true;
	pointer.shift = shift;
	pointer.control = control;
	ui.keys = keys;
	gui::nodes_begin ( ui, look, font, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, pointer );

	int32_t holder = gui::row ( ui, "holder" );

	gui::size ( ui, holder, 200.0f, 0.0f );

	bool committed = gui::field_kept ( gui::text_field ( ui, "name", "hello world", out ) );

	gui::end ( ui );
	gui::nodes_end ( ui );

	return committed;

}

const gui::node* tests::gui_field_point ( gui::context& ui, const gui::theme& look, const fonts::face* font, float x, bool down, bool twice, const char* shown ) {

	gui::pointer_state pointer;
	stock::text out;

	pointer.x = x;
	pointer.y = 14.0f;
	pointer.inside = true;
	pointer.down = down;
	pointer.twice = twice;
	ui.keys = gui::keyboard_state ( );
	gui::nodes_begin ( ui, look, font, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, pointer );

	int32_t holder = gui::row ( ui, "holder" );

	gui::size ( ui, holder, 200.0f, 0.0f );
	gui::text_field ( ui, "name", shown, out );
	gui::end ( ui );
	gui::nodes_end ( ui );

	return gui::nodes_find ( ui, ui.focus );

}

void tests::gui_fields_place_the_caret_by_pointer ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;
	gui::context ui;
	gui::theme look = gui::style_dark ( );
	fonts::text_layout made;
	const char* words = "hello world";

	fonts::pixel_font_open ( bytes, font );
	gui_field_point ( ui, look, &font, 40.0f, false, false, words );
	gui_field_point ( ui, look, &font, 40.0f, true, false, words );

	const gui::node* field = gui_field_point ( ui, look, &font, 40.0f, false, false, words );

	if ( !report.expect ( field && ui.caret == 11 && ui.anchor < 0, "the first click focuses the field with the caret at its end" ) )
		return;

	gui::field_layout ( ui, *field, field->words, made );

	float left = field->x + gui::field_lead ( *field );
	float second = left + fonts::layout_caret ( made, 2 ) + 1.0f;
	float eighth = left + fonts::layout_caret ( made, 8 ) + 1.0f;

	gui_field_point ( ui, look, &font, second, true, false, words );
	gui_field_point ( ui, look, &font, second, false, false, words );
	report.expect ( ui.caret == 2 && ui.anchor < 0, "the next click puts the caret between the letters under the pointer" );
	gui_field_point ( ui, look, &font, second, true, false, words );
	gui_field_point ( ui, look, &font, eighth, true, false, words );
	report.expect ( ui.anchor == 2 && ui.caret == 8 && gui::field_selected ( ui ) == "llo wo", "dragging selects from where the press began" );
	gui_field_point ( ui, look, &font, eighth, false, false, words );
	report.expect ( ui.anchor == 2 && ui.caret == 8, "and the selection stays when the button is let go" );
	gui_field_point ( ui, look, &font, eighth, true, true, words );
	gui_field_point ( ui, look, &font, eighth, false, false, words );
	report.same ( gui::field_selected ( ui ), "world", "a double click selects the word" );

	gui::context wide;
	const char* longest = "a value that is far longer than the field it is shown and edited in";

	gui_field_point ( wide, look, &font, 40.0f, false, false, longest );
	gui_field_point ( wide, look, &font, 40.0f, true, false, longest );
	field = gui_field_point ( wide, look, &font, 40.0f, false, false, longest );

	if ( !report.expect ( field && field->slide > 0.0f, "a value longer than its field slides to show the caret at its end" ) )
		return;

	gui::field_layout ( wide, *field, field->words, made );

	float shown = gui::field_lead ( *field ) - field->slide + fonts::layout_caret ( made, wide.caret );

	report.expect ( shown > 0.0f && shown < field->width, "with the caret inside it" );
	wide.caret = 0;
	field = gui_field_point ( wide, look, &font, 40.0f, false, false, longest );
	report.expect ( field && field->slide == 0.0f, "and slides back with the caret" );

}

void tests::gui_fields_select_copy_cut_and_paste ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;
	gui::context ui;
	gui::theme look = gui::style_dark ( );
	gui::keyboard_state none;
	gui_clip_bench clip;
	stock::text out;

	fonts::pixel_font_open ( bytes, font );
	gui_field_frame ( ui, look, &font, true, false, none, "hello world", out );
	gui_field_frame ( ui, look, &font, true, true, none, "hello world", out );
	gui_field_frame ( ui, look, &font, true, false, none, "hello world", out );

	auto chord = [ & ] ( const char* words ) {

		gui::keyboard_state keys;

		keys.chord = stock::text ( words );
		gui_field_keys ( ui, look, &font, keys, false, true, out );

	};

	auto press = [ & ] ( gui::keyboard_state keys, bool shift, bool control ) {

		return gui_field_keys ( ui, look, &font, keys, shift, control, out );

	};

	gui::keyboard_state typed;
	gui::keyboard_state left;
	gui::keyboard_state back;
	gui::keyboard_state enter;

	typed.typed = stock::text ( "x" );
	left.left = true;
	back.backspace = true;
	enter.enter = true;

	chord ( "Ctrl+V" );
	report.expect ( ui.editing == "hello world" && clip.reads == 0, "without a clipboard, Ctrl+V does nothing" );

	ui.clipboard.read = gui_clip_read;
	ui.clipboard.write = gui_clip_write;
	ui.clipboard.given = &clip;
	chord ( "Ctrl+A" );
	report.expect ( ui.anchor == 0 && ui.caret == 11 && gui::field_selected ( ui ) == "hello world", "Ctrl+A selects all the text" );

	const gui::node* shown = nullptr;

	for ( const gui::node& one : ui.nodes )
		if ( one.kind == gui::node_kind::FIELD )
			shown = &one;

	report.expect ( shown && shown->anchor == 0 && shown->caret == 11, "and the field carries the selection to be painted" );

	chord ( "Ctrl+C" );
	report.expect ( clip.held == "hello world" && ui.editing == "hello world", "Ctrl+C copies the selection and leaves the text" );

	press ( typed, false, false );
	report.expect ( ui.editing == "x" && ui.caret == 1 && ui.anchor < 0, "typing over a selection replaces it" );

	chord ( "Ctrl+V" );
	report.expect ( ui.editing == "xhello world" && ui.caret == 12, "Ctrl+V pastes at the caret" );

	press ( back, false, true );
	report.expect ( ui.editing == "xhello " && ui.caret == 7, "Ctrl+Backspace takes the word before the caret" );

	press ( left, true, false );
	press ( left, true, false );
	press ( left, true, false );
	report.expect ( gui::field_selected ( ui ) == "lo " && ui.caret == 4, "Shift with the arrows selects, a letter at a time" );

	chord ( "Ctrl+X" );
	report.expect ( clip.held == "lo " && ui.editing == "xhel" && ui.caret == 4 && ui.anchor < 0, "Ctrl+X copies the selection and takes it out" );

	clip.held = stock::text ( "one\r\ntwo\tthree\n" );
	chord ( "Ctrl+V" );
	report.expect ( ui.editing == "xhelone two three", "pasting several lines keeps them on the field's one line" );

	press ( left, true, true );
	report.expect ( gui::field_selected ( ui ) == "three", "Ctrl+Shift+Left selects a word" );

	press ( left, false, false );
	report.expect ( ui.caret == 12 && ui.anchor < 0, "a plain arrow with a selection goes to its start and drops it" );

	chord ( "Ctrl+A" );
	press ( back, false, false );
	report.expect ( ui.editing.empty ( ) && ui.caret == 0, "Backspace takes a whole selection" );

	press ( typed, false, false );
	report.expect ( press ( enter, false, false ), "enter commits" );

	ui.anchor = 0;
	gui_field_frame ( ui, look, &font, true, true, none, "hello world", out );
	gui_field_frame ( ui, look, &font, true, false, none, "hello world", out );
	report.expect ( ui.focus != 0 && ui.anchor < 0 && ui.caret == 11, "and one focused again starts with none" );

	uint64_t field = ui.focus;

	press ( enter, false, false );
	ui.focus = field;
	ui.editing = stock::text ( "abc" );
	ui.caret = 3;
	ui.anchor = 1;
	press ( typed, false, false );
	report.expect ( ui.editing == "abcx", "a field handed the focus by code, as the finder and console do, starts with no selection left from before" );

}

bool tests::gui_pixel_near ( const uint8_t* at, const float* want ) {

	bool close = true;

	for ( int32_t c = 0; c < 3; c++ )
		close = close && stock::abs ( static_cast < float > ( at [ c ] ) / 255.0f - want [ c ] ) < 0.03f;

	return close;

}

bool tests::gui_hint_picture ( gpu::device on, const fonts::face* font, const char* shown, int32_t& dim, int32_t& bright ) {

	gui::context ui;
	gui::theme look = gui::style_dark ( );
	gui::pointer_state nowhere;
	gui_picture picture;
	stock::list < uint8_t > pixels;
	stock::text why;
	stock::text out;
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	gui::nodes_begin ( ui, look, font, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, nowhere );

	int32_t holder = gui::row ( ui, "holder" );

	gui::size ( ui, holder, 200.0f, 0.0f );

	int32_t place = ui.nodes.count ( );

	gui::text_field ( ui, "name", shown, out );
	gui::field_hint ( ui, place, "Type a name" );
	gui::end ( ui );
	gui::nodes_end ( ui );
	picture.ui = &ui;

	if ( !graphics::offscreen_draw ( on, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, clear, gui_picture_fill, &picture, pixels, why ) )
		return false;

	const float* dim_color = gui::style_color ( look, gui::tone::TEXT_DIM );
	const float* text_color = gui::style_color ( look, gui::tone::TEXT );

	dim = 0;
	bright = 0;

	for ( int32_t y = 0; y < 28; y++ ) {

		for ( int32_t x = 0; x < 200; x++ ) {

			const uint8_t* at = pixels.data ( ) + ( static_cast < int64_t > ( y ) * GUI_TEST_WIDTH + x ) * 4;

			dim += gui_pixel_near ( at, dim_color ) ? 1 : 0;
			bright += gui_pixel_near ( at, text_color ) ? 1 : 0;

		}

	}

	return true;

}

void tests::gui_fields_show_a_hint_while_empty ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	stock::list < uint8_t > bytes;
	fonts::face font;
	int32_t empty_dim = 0;
	int32_t empty_bright = 0;
	int32_t full_dim = 0;
	int32_t full_bright = 0;

	fonts::pixel_font_open ( bytes, font );

	bool drawn = gui_hint_picture ( on, &font, "", empty_dim, empty_bright ) && gui_hint_picture ( on, &font, "abc", full_dim, full_bright );

	gpu::device_close ( on );

	if ( !report.expect ( drawn, "fields draw on the reference" ) )
		return;

	report.expect ( empty_dim > 20 && empty_bright == 0, "an empty field shows its hint in the dim tone" );
	report.expect ( full_dim == 0 && full_bright > 10, "a field with a value shows the value instead" );

}

double tests::gui_slider_frame ( gui::context& ui, const gui::theme& look, float x, bool down, double value ) {

	gui::pointer_state pointer;
	double picked = value;

	pointer.x = x;
	pointer.y = 14.0f;
	pointer.down = down;
	pointer.inside = true;
	gui::nodes_begin ( ui, look, nullptr, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, pointer );
	gui::row ( ui, "holder" );

	int32_t place = ui.nodes.count ( );
	bool changed = gui::slider ( ui, "amount", value, 0.0, 100.0, picked );

	gui::size ( ui, place, 200.0f, 0.0f );
	gui::end ( ui );
	gui::nodes_end ( ui );

	return changed ? picked : value;

}

void tests::gui_sliders_follow_the_pointer ( check& report ) {

	gui::context ui;
	gui::theme look = gui::style_dark ( );
	double value = 50.0;

	value = gui_slider_frame ( ui, look, 300.0f, false, value );
	report.expect ( value == 50.0 && ui.nodes [ 2 ].kind == gui::node_kind::SLIDER && ui.nodes [ 2 ].width == 200.0f && ui.nodes [ 2 ].height == look.control_height && ui.nodes [ 2 ].amount == 0.5f, "a slider shows its value as an amount along its width, a control's height tall" );

	value = gui_slider_frame ( ui, look, 4.0f, true, value );
	report.expect ( value == 0.0 && ui.nodes [ 2 ].pressed, "pressing at its start picks the least value" );

	value = gui_slider_frame ( ui, look, 100.0f, true, value );
	report.expect ( value == 50.0, "dragging to the middle picks the middle" );

	value = gui_slider_frame ( ui, look, 500.0f, true, value );
	report.expect ( value == 100.0 && ui.nodes [ 2 ].amount == 1.0f, "dragging past its end stops at the most" );

	value = gui_slider_frame ( ui, look, 500.0f, false, value );
	value = gui_slider_frame ( ui, look, 100.0f, false, value );
	report.expect ( value == 100.0 && !ui.nodes [ 2 ].pressed, "letting go keeps the value, and moving over it changes nothing" );

	value = gui_slider_frame ( ui, look, 300.0f, true, value );
	value = gui_slider_frame ( ui, look, 100.0f, true, value );
	report.expect ( value == 100.0, "a press that starts elsewhere does not grab it" );

}

void tests::gui_scroll_frame ( gui::context& ui, const gui::theme& look, float x, float y, float wheel ) {

	gui::pointer_state pointer;

	pointer.x = x;
	pointer.y = y;
	pointer.inside = true;
	pointer.wheel = wheel;
	gui::nodes_begin ( ui, look, nullptr, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, pointer );

	int32_t holder = gui::column ( ui, "holder" );

	gui::size ( ui, holder, 200.0f, 100.0f );
	gui::scroller ( ui, "list" );

	for ( int32_t i = 0; i < 10; i++ ) {

		stock::writer key;

		key.add ( "item " ).number ( i );

		int32_t item = gui::column ( ui, key.get ( ), 0.0f, 0.0f );

		gui::size ( ui, item, 0.0f, 30.0f );
		gui::end ( ui );

	}

	gui::end ( ui );
	gui::end ( ui );
	gui::nodes_end ( ui );

}

void tests::gui_across_frame ( gui::context& ui, const gui::theme& look, float wheel, float wheel_across, bool shift ) {

	gui::pointer_state pointer;

	pointer.x = 50.0f;
	pointer.y = 20.0f;
	pointer.inside = true;
	pointer.wheel = wheel;
	pointer.wheel_across = wheel_across;
	pointer.shift = shift;
	gui::nodes_begin ( ui, look, nullptr, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, pointer );
	gui::size ( ui, gui::column ( ui, "holder" ), 200.0f, 100.0f );
	gui::scroller ( ui, "page" );
	gui::scroller_across ( ui, "strips", 10.0f );

	for ( int32_t i = 0; i < 5; i++ ) {

		gui::size ( ui, gui::column ( ui, "strip", 0.0f, 0.0f, i ), 90.0f, 130.0f );
		gui::end ( ui );

	}

	gui::end ( ui );
	gui::end ( ui );
	gui::end ( ui );
	gui::nodes_end ( ui );

}

void tests::gui_scrollers_go_sideways ( check& report ) {

	gui::context ui;
	gui::theme look = gui::style_dark ( );

	for ( int32_t i = 0; i < 3; i++ )
		gui_across_frame ( ui, look, 0.0f, 0.0f, false );

	report.expect ( ui.nodes [ 3 ].width == 194.0f && ui.nodes [ 3 ].content == 490.0f && ui.nodes [ 8 ].x == 400.0f && ui.nodes [ 8 ].y == ui.nodes [ 4 ].y, "strips wider than their room stay in one row" );
	report.expect ( ui.nodes [ 3 ].height == 136.0f && ui.nodes [ 2 ].content == 136.0f, "with 6 pixels under them for the bar" );
	gui_across_frame ( ui, look, -0.5f, 0.0f, false );
	report.expect ( ui.nodes [ 2 ].scroll == 24.0f && ui.nodes [ 3 ].scroll == 0.0f, "the wheel turns the page they are on" );
	gui_across_frame ( ui, look, -1.0f, 0.0f, true );
	report.expect ( ui.nodes [ 2 ].scroll == 24.0f && ui.nodes [ 3 ].scroll == 48.0f && ui.nodes [ 8 ].x == 352.0f, "with Shift it turns the strips" );
	gui_across_frame ( ui, look, 0.0f, 1.0f, false );
	report.expect ( ui.nodes [ 2 ].scroll == 24.0f && ui.nodes [ 3 ].scroll == 96.0f, "a wheel that tilts turns them too" );
	gui_across_frame ( ui, look, -20.0f, 0.0f, true );
	report.expect ( ui.nodes [ 3 ].scroll == 296.0f && ui.nodes [ 8 ].x + ui.nodes [ 8 ].width == ui.nodes [ 3 ].x + ui.nodes [ 3 ].width, "and they stop with the last one whole" );

}

void tests::gui_headings_line_up_with_scrolled_rows ( check& report ) {

	const int32_t lengths [ ] = { 2, 10 };

	for ( int32_t rows : lengths ) {

		gui::context ui;
		gui::theme look;
		gui::pointer_state pointer;
		int32_t heading = 0;
		int32_t value = 0;

		for ( int32_t frame = 0; frame < 3; frame++ ) {

			gui::nodes_begin ( ui, look, nullptr, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, pointer );
			gui::size ( ui, gui::column ( ui, "table" ), 200.0f, 100.0f );
			gui::row ( ui, "head" );
			gui::grow ( ui, gui::label ( ui, "Name" ), 1.0f );
			heading = gui::label ( ui, "Total" );
			gui::size ( ui, heading, 60.0f, 20.0f );
			gui::end ( ui );

			int32_t list = gui::scroller ( ui, "rows" );

			gui::scroller_heading ( ui, list, heading );

			for ( int32_t i = 0; i < rows; i++ ) {

				gui::row ( ui, "row", 0.0f, 0.0f, i );
				gui::grow ( ui, gui::label ( ui, "one" ), 1.0f );
				value = gui::label ( ui, "1" );
				gui::size ( ui, value, 60.0f, 20.0f );
				gui::end ( ui );

			}

			gui::end ( ui );
			gui::end ( ui );
			gui::nodes_end ( ui );

		}

		report.close ( ui.nodes [ heading ].x, ui.nodes [ value ].x, 0.01, rows == 2 ? "a heading starts where its values do in a short list" : "and still does once the list needs a scroll bar" );

	}

}

void tests::gui_scrollers_scroll_and_clip ( check& report ) {

	gui::context ui;
	gui::theme look = gui::style_dark ( );

	gui_scroll_frame ( ui, look, 300.0f, 150.0f, 0.0f );

	const gui::node& list = ui.nodes [ 2 ];

	report.expect ( list.scrolls && list.height == 100.0f && list.content == 300.0f && ui.nodes [ 3 ].y == 0.0f && ui.nodes [ 12 ].y == 270.0f, "a scroller keeps its children whole and knows how tall they are" );

	gui_scroll_frame ( ui, look, 50.0f, 50.0f, -1.0f );
	report.expect ( ui.nodes [ 2 ].scroll == 48.0f && ui.nodes [ 3 ].y == -48.0f, "a wheel notch over it scrolls them up by 48 pixels" );

	gui_scroll_frame ( ui, look, 50.0f, 50.0f, -10.0f );
	report.expect ( ui.nodes [ 2 ].scroll == 200.0f && ui.nodes [ 12 ].y == 70.0f, "and it stops at the end" );

	gui_scroll_frame ( ui, look, 50.0f, 50.0f, 10.0f );
	report.expect ( ui.nodes [ 2 ].scroll == 0.0f, "and at the start" );

	gui_scroll_frame ( ui, look, 300.0f, 150.0f, -1.0f );
	report.expect ( ui.nodes [ 2 ].scroll == 0.0f, "the wheel away from it does nothing" );

	gui_scroll_frame ( ui, look, 50.0f, 130.0f, 0.0f );
	gui_scroll_frame ( ui, look, 50.0f, 130.0f, 0.0f );
	report.expect ( !ui.nodes [ 7 ].hovered && ui.nodes [ 7 ].y == 120.0f && ui.nodes [ 7 ].clip_bottom == 100.0f, "a child scrolled out of sight is clipped, so the pointer below cannot reach it" );

	gui_scroll_frame ( ui, look, 50.0f, 40.0f, 0.0f );
	gui_scroll_frame ( ui, look, 50.0f, 40.0f, 0.0f );
	report.expect ( ui.nodes [ 4 ].hovered, "while one in sight is hovered as usual" );

}

void tests::gui_viewport_paint ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	gui_viewport_seen& seen = *static_cast < gui_viewport_seen* > ( given );
	const float red [ 4 ] = { 1.0f, 0.0f, 0.0f, 1.0f };

	seen.x = x;
	seen.width = width;
	graphics::canvas_rectangle ( paint, -1000.0f, -1000.0f, 3000.0f, 3000.0f, red );

}

bool tests::gui_viewport_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	gui_viewport_seen& seen = *static_cast < gui_viewport_seen* > ( given );

	gui::paint_all ( *seen.ui, paint );

	return true;

}

void tests::gui_viewports_draw_inside_their_box ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	gui::context ui;
	gui::theme look = gui::style_dark ( );
	gui::pointer_state nowhere;
	gui_viewport_seen seen;
	stock::list < uint8_t > pixels;
	stock::text why;
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	seen.ui = &ui;
	gui::nodes_begin ( ui, look, nullptr, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, nowhere );

	int32_t line = gui::row ( ui, "line" );

	gui::grow ( ui, line, 1.0f );

	int32_t side = gui::column ( ui, "side" );

	gui::size ( ui, side, 100.0f, 0.0f );
	gui::end ( ui );
	gui::viewport ( ui, "view", gui_viewport_paint, &seen );
	gui::end ( ui );
	gui::nodes_end ( ui );

	bool drawn = graphics::offscreen_draw ( on, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, clear, gui_viewport_fill, &seen, pixels, why );

	gpu::device_close ( on );

	if ( !report.expect ( drawn, drawn ? "a viewport draws on the reference" : why.get ( ) ) )
		return;

	auto red = [ & ] ( int32_t x, int32_t y ) {

		const uint8_t* at = pixels.data ( ) + ( static_cast < int64_t > ( y ) * GUI_TEST_WIDTH + x ) * 4;

		return at [ 0 ] > 240 && at [ 1 ] < 16 && at [ 2 ] < 16;

	};

	report.expect ( seen.x == 100.0f && seen.width == 220.0f, "the draw is handed the viewport's place and size" );
	report.expect ( red ( 200, 80 ) && red ( 105, 10 ), "what it draws fills the viewport" );
	report.expect ( !red ( 50, 80 ) && !red ( 95, 10 ), "and nothing of it spills outside" );

}

void tests::gui_long_words_end_in_dots ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;
	gui::context ui;
	gui::theme look = gui::style_dark ( );
	gui::pointer_state pointer;
	stock::text words ( "samples/ember/project" );
	float width = 0.0f;
	float tall = 0.0f;

	fonts::pixel_font_open ( bytes, font );
	gui::nodes_begin ( ui, look, &font, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, pointer );
	gui::layout_text ( ui, words.get ( ), look.text, width, tall );
	report.expect ( gui::paint_fit ( ui, words, look.text, width ) == words, "words that fit are drawn whole" );

	stock::text cut = gui::paint_fit ( ui, words, look.text, width * 0.5f );
	float cut_width = 0.0f;

	gui::layout_text ( ui, cut.get ( ), look.text, cut_width, tall );
	report.expect ( cut.ends ( PAINT_DOTS ) && words.starts ( cut.part ( 0, cut.size ( ) - 3 ).get ( ) ) && cut_width <= width * 0.5f + 0.5f, cut.get ( ) );
	report.expect ( gui::paint_fit ( ui, stock::text ( "one\ntwo three four" ), look.text, 4.0f ).find ( PAINT_DOTS ) < 0, "lines of several rows are left alone" );

	stock::text tail = gui::paint_fit ( ui, words, look.text, width * 0.5f, true );
	float tail_width = 0.0f;

	gui::layout_text ( ui, tail.get ( ), look.text, tail_width, tall );
	report.expect ( tail.starts ( PAINT_DOTS ) && words.ends ( tail.part ( 3, tail.size ( ) - 3 ).get ( ) ) && tail_width <= width * 0.5f + 0.5f && tail.ends ( "project" ), "a path keeps its end instead, the dots in front" );

	stock::text name ( "glean.lathe" );
	float name_width = 0.0f;

	gui::layout_text ( ui, name.get ( ), look.text, name_width, tall );

	stock::text both = gui::paint_fit ( ui, name, look.text, name_width - 20.0f, false, true );
	float both_width = 0.0f;
	int32_t dots = both.find ( PAINT_DOTS );

	gui::layout_text ( ui, both.get ( ), look.text, both_width, tall );
	report.expect ( dots > 0 && dots < both.size ( ) - 3 && name.starts ( both.part ( 0, dots ).get ( ) ) && name.ends ( both.part ( dots + 3, both.size ( ) - dots - 3 ).get ( ) ) && both_width <= name_width - 19.5f, both.get ( ) );

	stock::text number ( "-1.1804185886867344" );
	stock::text tiny ( "0.0000000000123456" );
	float number_width = 0.0f;
	float brief_width = 0.0f;

	gui::layout_text ( ui, number.get ( ), look.text, number_width, tall );
	gui::layout_text ( ui, "-1.180", look.text, brief_width, tall );
	report.expect ( gui::paint_fit_number ( ui, number, look.text, number_width ) == number, "a number that fits keeps every digit" );
	report.same ( gui::paint_fit_number ( ui, number, look.text, brief_width ), "-1.180", "one that does not is drawn with the decimals that fit" );
	report.expect ( gui::paint_fit_number ( ui, tiny, look.text, brief_width ).find ( PAINT_DOTS ) >= 0, "and one that would read as nothing ends in dots instead" );
	gui::nodes_end ( ui );

}

void tests::gui_tab_frame ( gui::context& ui, const gui::theme& look, float x, float y, bool down, bool& clicked, bool& held ) {

	gui::pointer_state pointer;

	pointer.x = x;
	pointer.y = y;
	pointer.down = down;
	pointer.inside = true;
	gui::nodes_begin ( ui, look, nullptr, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, pointer );

	int32_t holder = gui::row ( ui, "holder" );

	gui::grow ( ui, holder, 1.0f );
	gui::size ( ui, gui::column ( ui, "left" ), 100.0f, 0.0f );
	gui::end ( ui );
	held = gui::grip ( ui, "grip", true );
	gui::grow ( ui, gui::column ( ui, "right" ), 1.0f );
	clicked = gui::tab ( ui, "scene", "Scene", true, true );
	gui::end ( ui );
	gui::end ( ui );
	gui::overlay ( ui, "mark", 30.0f, 40.0f, 50.0f, 20.0f, gui::tone::ACCENT_SOFT );
	gui::end ( ui );
	gui::nodes_end ( ui );

}

void tests::gui_tabs_grips_and_overlays ( check& report ) {

	gui::context ui;
	gui::theme look = gui::style_dark ( );
	bool clicked = false;
	bool held = false;

	gui_tab_frame ( ui, look, 0.0f, 0.0f, false, clicked, held );

	const gui::node& grip = ui.nodes [ 3 ];
	const gui::node& tab = ui.nodes [ 5 ];
	const gui::node& mark = ui.nodes [ 6 ];

	report.expect ( grip.kind == gui::node_kind::GRIP && grip.x == 100.0f && grip.width == look.space_small && grip.height == GUI_TEST_HEIGHT, "a grip is a gap the theme's small spacing wide, as tall as its row" );
	report.expect ( tab.kind == gui::node_kind::TAB && tab.selected && tab.focused && tab.x == 100.0f + look.space_small && tab.height == look.control_height, "a shown tab in the marked group is selected and marked" );
	report.expect ( mark.placed && mark.x == 30.0f && mark.y == 40.0f && mark.width == 50.0f && mark.height == 20.0f && ui.nodes [ 1 ].height == GUI_TEST_HEIGHT, "an overlay sits where it was put and takes no room from the others" );

	float grip_x = grip.x + 2.0f;
	float tab_x = tab.x + 4.0f;
	float tab_y = tab.y + 4.0f;

	gui_tab_frame ( ui, look, grip_x, 50.0f, false, clicked, held );
	gui_tab_frame ( ui, look, grip_x, 50.0f, true, clicked, held );
	report.expect ( held, "pressing a grip holds it" );

	gui_tab_frame ( ui, look, 250.0f, 50.0f, true, clicked, held );
	report.expect ( held && ui.nodes [ 3 ].pressed, "and it stays held while the pointer moves away" );

	gui_tab_frame ( ui, look, 250.0f, 50.0f, false, clicked, held );
	report.expect ( !held, "until the button comes up" );

	gui_tab_frame ( ui, look, tab_x, tab_y, false, clicked, held );
	gui_tab_frame ( ui, look, tab_x, tab_y, true, clicked, held );
	gui_tab_frame ( ui, look, tab_x, tab_y, false, clicked, held );
	report.expect ( clicked, "a tab clicks like a button" );

}

bool tests::gui_block_frame ( gui::context& ui, const gui::theme& look, float x, float y, bool down, bool blocking, bool& item ) {

	gui::pointer_state pointer;

	pointer.x = x;
	pointer.y = y;
	pointer.down = down;
	pointer.inside = true;
	gui::nodes_begin ( ui, look, nullptr, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, pointer );

	bool pressed = gui::button ( ui, "Under" );
	int32_t mark = gui::overlay ( ui, "mark", 0.0f, 0.0f, 120.0f, 60.0f, gui::tone::RAISED );

	if ( blocking )
		gui::blocking ( ui, mark );

	item = gui::menu_item ( ui, "item", "Item", "Ctrl+I", true );
	gui::end ( ui );
	gui::nodes_end ( ui );

	return pressed;

}

void tests::gui_blocking_overlays_hold_the_pointer ( check& report ) {

	gui::context ui;
	gui::theme look = gui::style_dark ( );
	bool item = false;
	bool clicked = false;

	for ( int32_t i = 0; i < 2; i++ )
		gui_block_frame ( ui, look, 10.0f, 10.0f, false, false, item );

	report.expect ( ui.nodes [ 1 ].hovered && ui.nodes [ 3 ].hovered, "without blocking, both the button and the item under the pointer are hovered" );

	for ( int32_t i = 0; i < 2; i++ )
		gui_block_frame ( ui, look, 10.0f, 10.0f, false, true, item );

	report.expect ( !ui.nodes [ 1 ].hovered && ui.nodes [ 3 ].hovered && ui.nodes [ 2 ].blocks && ui.blocks.count ( ) == 1, "a blocking overlay keeps the pointer from what lies under it, not from its own children" );

	clicked = gui_block_frame ( ui, look, 10.0f, 10.0f, true, true, item ) || clicked;
	clicked = gui_block_frame ( ui, look, 10.0f, 10.0f, false, true, item ) || clicked;
	report.expect ( !clicked && item, "so a click there picks the item and never the button" );
	report.expect ( ui.nodes [ 3 ].kind == gui::node_kind::MENU_ITEM && ui.nodes [ 3 ].hint == "Ctrl+I", "a menu item keeps its shortcut to draw at its right" );

}

void tests::gui_tabs_shrink_to_fit ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;
	gui::context ui;
	gui::theme look = gui::style_dark ( );
	gui::pointer_state pointer;

	fonts::pixel_font_open ( bytes, font );
	gui::nodes_begin ( ui, look, &font, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, pointer );
	gui::size ( ui, gui::row ( ui, "wide" ), 400.0f, 0.0f );
	gui::tab ( ui, "a", "Console", true, false );
	gui::tab ( ui, "b", "Inspector", false, false );
	gui::end ( ui );
	gui::size ( ui, gui::row ( ui, "narrow" ), 120.0f, 0.0f );
	gui::tab ( ui, "a", "Console", true, false );
	gui::tab ( ui, "b", "Inspector", false, false );
	gui::end ( ui );
	gui::nodes_end ( ui );

	const gui::node& wide_a = ui.nodes [ 2 ];
	const gui::node& wide_b = ui.nodes [ 3 ];
	const gui::node& narrow_a = ui.nodes [ 5 ];
	const gui::node& narrow_b = ui.nodes [ 6 ];

	report.expect ( wide_a.width == wide_a.measured_width && wide_b.width == wide_b.measured_width, "tabs keep their size when there is room" );
	report.expect ( narrow_a.width + narrow_b.width <= 120.0f && narrow_b.x + narrow_b.width <= 120.0f && narrow_a.width == narrow_b.width && narrow_b.width < wide_b.width, "and when there is not, the widest give way first until they fit, staying inside their row" );

	float both = wide_a.measured_width + wide_b.measured_width;

	gui::nodes_begin ( ui, look, &font, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, pointer );
	gui::size ( ui, gui::row ( ui, "close" ), both - 10.0f, 0.0f );
	gui::tab ( ui, "a", "Console", true, false );
	gui::tab ( ui, "b", "Inspector", false, false );
	gui::end ( ui );
	gui::nodes_end ( ui );
	report.expect ( ui.nodes [ 2 ].width == ui.nodes [ 2 ].measured_width && ui.nodes [ 3 ].width == ui.nodes [ 3 ].measured_width - 10.0f, "a little too little room is taken from the widest alone" );

}

int32_t tests::gui_grid_frame ( gui::context& ui, const gui::theme& look, const fonts::face* font, float x, float y, bool down, bool twice ) {

	gui::pointer_state pointer;
	const char* names [ 5 ] = { "art", "module", "project", "glean.actions", "sounds" };
	int32_t result = 0;

	pointer.x = x;
	pointer.y = y;
	pointer.down = down;
	pointer.inside = true;
	pointer.twice = twice;
	gui::nodes_begin ( ui, look, font, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, pointer );
	gui::size ( ui, gui::column ( ui, "holder" ), 300.0f, 0.0f );
	gui::grid ( ui, "grid", 128.0f, 108.0f, 4.0f );

	for ( int32_t i = 0; i < 5; i++ ) {

		int32_t done = gui::tile ( ui, names [ i ], names [ i ], i == 3 ? gui::glyph::LIST : gui::glyph::FOLDER, i == 1, i );

		if ( done != TILE_NONE )
			result = done * 10 + i;

	}

	gui::end ( ui );
	gui::end ( ui );
	gui::nodes_end ( ui );

	return result;

}

void tests::gui_grids_wrap_tiles ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;
	gui::context ui;
	gui::theme look = gui::style_dark ( );

	fonts::pixel_font_open ( bytes, font );
	gui_grid_frame ( ui, look, &font, -10.0f, -10.0f, false, false );
	gui_grid_frame ( ui, look, &font, -10.0f, -10.0f, false, false );

	stock::list < gui::node > tiles;

	for ( const gui::node& one : ui.nodes )
		if ( one.kind == gui::node_kind::TILE )
			tiles.push ( one );

	const gui::node& grid = ui.nodes [ 2 ];

	if ( !report.expect ( tiles.count ( ) == 5 && grid.wraps, "a grid holds a tile for each entry" ) )
		return;

	report.expect ( tiles [ 0 ].x == tiles [ 2 ].x && tiles [ 1 ].x == tiles [ 0 ].x + 132.0f && tiles [ 2 ].y == tiles [ 0 ].y + 112.0f && tiles [ 4 ].y == tiles [ 0 ].y + 224.0f, "two columns fit in 300 pixels, so five tiles take three rows" );
	report.expect ( grid.height == 108.0f * 3.0f + 8.0f && tiles [ 0 ].width == 128.0f && tiles [ 0 ].height == 108.0f, "the grid is as tall as its rows and each tile fills its cell" );
	report.expect ( tiles [ 1 ].selected && !tiles [ 0 ].selected, "a selected tile is marked" );

	const gui::node* name = nullptr;

	for ( const gui::node& one : ui.nodes )
		if ( one.kind == gui::node_kind::TEXT && one.words.ends ( "actions" ) )
			name = &one;

	report.expect ( name && name->words.starts ( "g" ) && name->words.ends ( "...actions" ) && tiles [ 3 ].tip == "glean.actions", name ? name->words.get ( ) : "the long name is shown" );

	int32_t first = -1;

	for ( int32_t i = 0; i < ui.nodes.count ( ) && first < 0; i++ )
		if ( ui.nodes [ i ].kind == gui::node_kind::TILE )
			first = i;

	int32_t mark = gui::tile_icon ( ui, first );
	const gui::node* label = nullptr;

	for ( int32_t i = first + 1; i < ui.nodes.count ( ) && !label; i++ )
		if ( ui.nodes [ i ].parent == first && ui.nodes [ i ].kind == gui::node_kind::TEXT )
			label = &ui.nodes [ i ];

	if ( report.expect ( mark >= 0 && label, "a tile holds its icon and its name" ) ) {

		float above = ui.nodes [ mark ].y - ui.nodes [ first ].y;
		float below = ui.nodes [ first ].y + ui.nodes [ first ].height - ( label->y + label->height );

		report.expect ( stock::abs ( above - below ) <= 1.0f, "the icon and the name sit in the middle of the tile, as much room above as below" );

	}

	float x = tiles [ 2 ].x + 20.0f;
	float y = tiles [ 2 ].y + 20.0f;

	gui_grid_frame ( ui, look, &font, x, y, false, false );
	report.expect ( gui_grid_frame ( ui, look, &font, x, y, true, false ) == 0 && gui_grid_frame ( ui, look, &font, x, y, false, false ) == TILE_PICKED * 10 + 2, "a click on a tile picks it" );
	report.expect ( gui_grid_frame ( ui, look, &font, x, y, true, true ) == TILE_OPENED * 10 + 2, "and a double click opens it on the second press" );
	gui_grid_frame ( ui, look, &font, x, y, false, false );

	int32_t shown = gui::tile_icon ( ui, 3 );
	gui::node icon = ui.nodes [ shown >= 0 ? shown : 0 ];

	report.expect ( shown >= 0 && icon.kind == gui::node_kind::ICON && icon.width == TILE_ICON && icon.shape == gui::glyph::FOLDER, "each tile shows its icon above its name" );

}

void tests::gui_pictures_show_in_tiles ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	stock::text root;

	if ( os::folder_temp_make ( "lathe-pictures", root ) != os::file_error::NONE ) {

		gpu::device_close ( on );
		report.expect ( false, "a temporary folder is made" );

		return;

	}

	image::picture red;
	stock::list < uint8_t > bytes;
	stock::text path = stock::path_join ( root, "red.png" );
	stock::text junk = stock::path_join ( root, "junk.png" );

	red.create ( 16, 8, image::layout::RGBA8 );

	for ( int32_t i = 0; i < 16 * 8; i++ ) {

		red.pixels [ i * 4 + 0 ] = 255;
		red.pixels [ i * 4 + 1 ] = 0;
		red.pixels [ i * 4 + 2 ] = 0;
		red.pixels [ i * 4 + 3 ] = 255;

	}

	image::png_write ( red, bytes );
	os::file_replace ( path, bytes );
	os::file_replace ( junk, "not a picture", 13 );

	gui::context ui;
	gui::theme look = gui::style_dark ( );
	gui::pointer_state nowhere;
	gui_picture picture;
	stock::list < uint8_t > pixels;
	stock::text why;
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	for ( int32_t frame = 0; frame < 2; frame++ ) {

		gui::nodes_begin ( ui, look, nullptr, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, nowhere );
		gui::size ( ui, gui::column ( ui, "holder" ), 300.0f, 0.0f );
		gui::grid ( ui, "grid", 128.0f, 108.0f, 4.0f );
		gui::tile ( ui, "red", "red.png", gui::glyph::PICTURE, false, 0, path.get ( ) );
		gui::tile ( ui, "junk", "junk.png", gui::glyph::PICTURE, false, 1, junk.get ( ) );
		gui::end ( ui );
		gui::end ( ui );
		gui::nodes_end ( ui );

	}

	picture.ui = &ui;

	bool drawn = graphics::offscreen_draw ( on, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, clear, gui_picture_fill, &picture, pixels, why );

	gpu::device_close ( on );
	os::folder_remove_tree ( root );

	if ( !report.expect ( drawn, drawn ? "the tiles draw on the reference" : why.get ( ) ) )
		return;

	stock::list < gui::node > shown;

	for ( const gui::node& one : ui.nodes )
		if ( one.kind == gui::node_kind::PICTURE )
			shown.push ( one );

	if ( !report.expect ( shown.count ( ) == 2, "a picture's tile shows the picture in place of an icon" ) )
		return;

	auto at = [ & ] ( float x, float y ) {

		const uint8_t* pixel = pixels.data ( ) + ( static_cast < int64_t > ( y ) * GUI_TEST_WIDTH + static_cast < int64_t > ( x ) ) * 4;

		return pixel [ 0 ] > 240 && pixel [ 1 ] < 16 && pixel [ 2 ] < 16;

	};

	const gui::node& good = shown [ 0 ];
	const gui::node& bad = shown [ 1 ];
	float middle_x = good.x + good.width * 0.5f;
	float middle_y = good.y + good.height * 0.5f;

	report.expect ( at ( middle_x, middle_y ) && at ( good.x + 2.0f, middle_y ) && at ( good.x + good.width - 3.0f, middle_y ), "the picture fills its square's width" );
	report.expect ( !at ( middle_x, good.y + 3.0f ) && !at ( middle_x, good.y + good.height - 3.0f ), "keeping its shape, half as tall as it is wide" );
	report.expect ( !at ( bad.x + bad.width * 0.5f, bad.y + bad.height * 0.5f ), "a file that does not read as a picture shows the picture icon" );

}

void tests::gui_audit_finds_trouble ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;
	gui::context ui;
	gui::theme look = gui::style_dark ( );
	gui::pointer_state pointer;
	stock::list < gui::audit_note > notes;

	fonts::pixel_font_open ( bytes, font );
	gui::nodes_begin ( ui, look, &font, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, pointer );
	gui::size ( ui, gui::row ( ui, "fine" ), 300.0f, 0.0f );
	gui::label ( ui, "fits" );
	gui::end ( ui );
	gui::nodes_end ( ui );
	gui::audit_run ( ui, notes );
	report.expect ( notes.empty ( ), "a layout with room for everything has nothing to report" );

	gui::nodes_begin ( ui, look, &font, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, pointer );
	gui::size ( ui, gui::row ( ui, "narrow" ), 60.0f, 0.0f );
	gui::grow ( ui, gui::label ( ui, "far too long for this" ), 1.0f );
	gui::end ( ui );
	gui::size ( ui, gui::row ( ui, "meant" ), 60.0f, 0.0f );

	int32_t meant = gui::label ( ui, "cut on purpose here" );

	gui::grow ( ui, meant, 1.0f );
	gui::keep_start ( ui, meant );
	gui::end ( ui );
	gui::size ( ui, gui::row ( ui, "full" ), 100.0f, 30.0f );
	gui::size ( ui, gui::column ( ui, "a" ), 80.0f, 20.0f );
	gui::end ( ui );
	gui::size ( ui, gui::column ( ui, "b" ), 80.0f, 20.0f );
	gui::end ( ui );
	gui::end ( ui );
	gui::size ( ui, gui::row ( ui, "crowded", -20.0f ), 200.0f, 30.0f );
	gui::size ( ui, gui::column ( ui, "c" ), 60.0f, 20.0f );
	gui::end ( ui );
	gui::size ( ui, gui::column ( ui, "d" ), 60.0f, 20.0f );
	gui::end ( ui );
	gui::end ( ui );
	gui::overlay ( ui, "beyond", GUI_TEST_WIDTH - 40.0f, 10.0f, 100.0f, 20.0f, gui::tone::RAISED );
	gui::end ( ui );
	gui::row ( ui, "flat" );

	int32_t flat = ui.nodes.count ( );
	stock::text typed;

	gui::text_field ( ui, "flat field", "", typed );
	gui::size ( ui, flat, 120.0f, 0.0f );
	gui::end ( ui );
	gui::nodes_end ( ui );
	gui::audit_run ( ui, notes );

	int32_t kinds [ AUDIT_KINDS ] = { };

	for ( const gui::audit_note& note : notes )
		kinds [ note.kind ]++;

	stock::writer said;

	if ( !notes.empty ( ) )
		gui::audit_write ( ui, notes [ 0 ], said );

	report.expect ( kinds [ AUDIT_CUT ] == 1 && notes [ 0 ].words == "far too long for this" && said.get ( ) [ 0 ] == 'c', said.get ( ) );
	report.expect ( ui.nodes [ meant ].cut_end, "text that may lose its end on purpose is not reported" );
	report.expect ( kinds [ AUDIT_SPILL ] == 1 && kinds [ AUDIT_OVERLAP ] == 1 && kinds [ AUDIT_OUTSIDE ] == 1, "and it names a box that spills out of its row, two that overlap and one off the screen" );
	report.expect ( kinds [ AUDIT_SQUASHED ] == 1, "and a control made shorter than a control should be" );

}

bool tests::gui_float_frame ( gui::context& ui, const gui::theme& look, const fonts::face* font, float x, float y, bool down, double time, bool escape, int32_t& picked ) {

	gui::pointer_state pointer;
	stock::list < stock::text > options;

	options.push ( stock::text ( "First" ) );
	options.push ( stock::text ( "Second" ) );
	options.push ( stock::text ( "Third" ) );
	pointer.x = x;
	pointer.y = y;
	pointer.down = down;
	pointer.inside = true;
	pointer.time = time;
	ui.keys.escape = escape;
	gui::nodes_begin ( ui, look, font, GUI_TEST_WIDTH, GUI_TEST_HEIGHT, pointer );
	gui::row ( ui, "bar", 8.0f );

	int32_t at = ui.nodes.count ( );

	gui::button ( ui, "Play" );
	gui::tip ( ui, at, "Plays the scene" );

	bool chosen = gui::choice ( ui, "pick", "First", options, picked );

	gui::end ( ui );
	gui::floating ( ui );
	gui::nodes_end ( ui );
	ui.keys = gui::keyboard_state ( );

	return chosen;

}

void tests::gui_tips_and_choices ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;
	gui::context ui;
	gui::theme look = gui::style_dark ( );
	int32_t picked = -1;

	fonts::pixel_font_open ( bytes, font );
	gui_float_frame ( ui, look, &font, -10.0f, -10.0f, false, 0.0, false, picked );

	gui::node play = ui.nodes [ 2 ];
	gui::node pick = ui.nodes [ 3 ];

	auto tip_shown = [ & ] ( ) {

		for ( const gui::node& one : ui.nodes )
			if ( one.kind == gui::node_kind::TEXT && one.words == "Plays the scene" )
				return true;

		return false;

	};

	gui_float_frame ( ui, look, &font, play.x + 4.0f, play.y + 4.0f, false, 1.0, false, picked );
	gui_float_frame ( ui, look, &font, play.x + 4.0f, play.y + 4.0f, false, 1.3, false, picked );
	report.expect ( !tip_shown ( ), "a tip waits while the pointer rests" );

	gui_float_frame ( ui, look, &font, play.x + 4.0f, play.y + 4.0f, false, 1.7, false, picked );
	report.expect ( tip_shown ( ) && ui.nodes.back ( ).kind == gui::node_kind::TEXT, "and shows after 0.6 seconds, over everything" );

	gui_float_frame ( ui, look, &font, play.x + 4.0f, play.y + 4.0f, true, 1.8, false, picked );
	gui_float_frame ( ui, look, &font, play.x + 4.0f, play.y + 4.0f, true, 1.9, false, picked );
	report.expect ( !tip_shown ( ), "a press hides it" );

	gui_float_frame ( ui, look, &font, play.x + 4.0f, play.y + 4.0f, false, 2.0, false, picked );
	gui_float_frame ( ui, look, &font, pick.x + 4.0f, pick.y + 4.0f, false, 2.1, false, picked );
	gui_float_frame ( ui, look, &font, pick.x + 4.0f, pick.y + 4.0f, true, 2.2, false, picked );
	report.expect ( ui.popup_id == pick.id, "pressing a choice opens its list" );

	gui_float_frame ( ui, look, &font, pick.x + 4.0f, pick.y + 4.0f, false, 2.3, false, picked );

	const gui::node* second = nullptr;

	for ( const gui::node& one : ui.nodes )
		if ( one.kind == gui::node_kind::MENU_ITEM && one.words == "Second" )
			second = &one;

	if ( !report.expect ( second != nullptr && second->y > pick.y + pick.height, "below it, each option an entry" ) )
		return;

	gui::node target = *second;
	bool chosen = false;

	gui_float_frame ( ui, look, &font, target.x + 4.0f, target.y + 4.0f, false, 2.4, false, picked );
	gui_float_frame ( ui, look, &font, target.x + 4.0f, target.y + 4.0f, true, 2.5, false, picked );
	gui_float_frame ( ui, look, &font, target.x + 4.0f, target.y + 4.0f, false, 2.6, false, picked );
	chosen = gui_float_frame ( ui, look, &font, target.x + 4.0f, target.y + 4.0f, false, 2.7, false, picked );
	report.expect ( chosen && picked == 1 && ui.popup_id == 0, "picking one closes the list and the choice returns it" );

	gui_float_frame ( ui, look, &font, pick.x + 4.0f, pick.y + 4.0f, true, 2.8, false, picked );
	gui_float_frame ( ui, look, &font, pick.x + 4.0f, pick.y + 4.0f, false, 2.9, false, picked );
	gui_float_frame ( ui, look, &font, pick.x + 4.0f, pick.y + 4.0f, false, 3.0, true, picked );
	report.expect ( ui.popup_id == 0, "and Escape closes it" );

	stock::text wrapped = gui::floating_wrap ( ui, stock::text ( "one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen" ), 160.0f );

	report.expect ( wrapped.find ( "\n" ) > 0 && wrapped.find ( "one two" ) == 0, "a long tip is broken into lines at spaces" );

}

void tests::gui_paragraphs_break_between_words ( check& report ) {

	gui::context ui;
	gui::theme look = gui::style_dark ( );
	gui::pointer_state nowhere;
	float wide = 0.0f;
	float tall = 0.0f;
	int32_t said = 0;
	fonts::face font;
	stock::list < uint8_t > bytes;

	fonts::pixel_font_open ( bytes, font );

	for ( int32_t frame = 0; frame < 2; frame++ ) {

		gui::nodes_begin ( ui, look, &font, 400.0f, 300.0f, nowhere );
		gui::layout_text ( ui, "one two three", look.text, wide, tall );

		int32_t side = gui::panel ( ui, "side", gui::tone::PANEL, 0.0f, 0.0f );

		gui::size ( ui, side, wide, 0.0f );
		said = gui::paragraph ( ui, "one two three four unbreakablewords five" );
		gui::end ( ui );
		gui::nodes_end ( ui );

	}

	report.expect ( ui.nodes [ said ].words == "one two three\nfour\nunbreakablewords\nfive", ui.nodes [ said ].words.get ( ) );
	report.expect ( stock::abs ( ui.nodes [ said ].height - tall * 4.0f ) < 4.0f, stock::writer ( ).add ( "four lines take four lines' height, but for rounding: " ).number ( ui.nodes [ said ].height ).add ( " and " ).number ( tall * 4.0f ).take ( ).get ( ) );

}

void tests::gui_numbers_start_where_other_fields_do ( check& report ) {

	gui::context ui;
	gui::theme look = gui::style_dark ( );
	gui::pointer_state nowhere;
	stock::text typed;
	const float widths [ 2 ] = { 120.0f, 40.0f };
	int32_t numbers [ 2 ] = { };
	int32_t words = 0;
	double out = 0.0;
	float tall = 0.0f;
	bool level = true;
	bool wide = true;
	bool thin = true;

	for ( int32_t frame = 0; frame < 2; frame++ ) {

		gui::nodes_begin ( ui, look, nullptr, 400.0f, 300.0f, nowhere );
		words = ui.nodes.count ( );
		gui::text_field ( ui, "words", "1.0", typed );
		gui::row ( ui, "numbers" );

		for ( int32_t i = 0; i < 2; i++ ) {

			numbers [ i ] = ui.nodes.count ( );
			gui::number ( ui, "number", "1.0", 1.0, 0.1, out, i );
			gui::size ( ui, numbers [ i ], widths [ i ], 0.0f );

		}

		gui::end ( ui );
		gui::nodes_end ( ui );

		const gui::node& roomy = ui.nodes [ numbers [ 0 ] ];
		const gui::node& tight = ui.nodes [ numbers [ 1 ] ];

		wide = wide && roomy.width == 120.0f && roomy.padding + roomy.inset == ui.nodes [ words ].padding;
		thin = thin && tight.width == 40.0f && tight.padding + tight.inset == look.space_small;
		tall = frame == 0 ? tight.height : tall;
		level = level && tall > 0.0f && roomy.height == tall && tight.height == tall;

	}

	report.expect ( wide, "a number with room is as far from its field's edge as words are, from its first frame on" );
	report.expect ( thin, "a narrow one gives its digits more of the width" );
	report.expect ( level, "and both keep one height from their first frame on" );

}
void tests::gui_tests ( suite& into ) {

	into.add ( "gui_lays_out_rows_and_columns", gui_lays_out_rows_and_columns );
	into.add ( "gui_buttons_click_once", gui_buttons_click_once );
	into.add ( "gui_ids_follow_keys", gui_ids_follow_keys );
	into.add ( "gui_paints_on_the_reference", gui_paints_on_the_reference );
	into.add ( "gui_drawn_icons_sit_in_the_middle", gui_drawn_icons_sit_in_the_middle );
	into.add ( "gui_every_icon_has_a_picture_of_its_own", gui_every_icon_has_a_picture_of_its_own );
	into.add ( "gui_fields_edit_and_commit", gui_fields_edit_and_commit );
	into.add ( "gui_fields_place_the_caret_by_pointer", gui_fields_place_the_caret_by_pointer );
	into.add ( "gui_fields_select_copy_cut_and_paste", gui_fields_select_copy_cut_and_paste );
	into.add ( "gui_fields_share_their_selection_and_paste_it_on_a_middle_click", gui_fields_share_their_selection_and_paste_it_on_a_middle_click );
	into.add ( "gui_fields_show_a_hint_while_empty", gui_fields_show_a_hint_while_empty );
	into.add ( "gui_sliders_follow_the_pointer", gui_sliders_follow_the_pointer );
	into.add ( "gui_headings_line_up_with_scrolled_rows", gui_headings_line_up_with_scrolled_rows );
	into.add ( "gui_scrollers_scroll_and_clip", gui_scrollers_scroll_and_clip );
	into.add ( "gui_scrollers_go_sideways", gui_scrollers_go_sideways );
	into.add ( "gui_paragraphs_break_between_words", gui_paragraphs_break_between_words );
	into.add ( "gui_numbers_start_where_other_fields_do", gui_numbers_start_where_other_fields_do );
	into.add ( "gui_viewports_draw_inside_their_box", gui_viewports_draw_inside_their_box );
	into.add ( "gui_long_words_end_in_dots", gui_long_words_end_in_dots );
	into.add ( "gui_tabs_grips_and_overlays", gui_tabs_grips_and_overlays );
	into.add ( "gui_blocking_overlays_hold_the_pointer", gui_blocking_overlays_hold_the_pointer );
	into.add ( "gui_tabs_shrink_to_fit", gui_tabs_shrink_to_fit );
	into.add ( "gui_grids_wrap_tiles", gui_grids_wrap_tiles );
	into.add ( "gui_pictures_show_in_tiles", gui_pictures_show_in_tiles );
	into.add ( "gui_audit_finds_trouble", gui_audit_finds_trouble );
	into.add ( "gui_tips_and_choices", gui_tips_and_choices );

}