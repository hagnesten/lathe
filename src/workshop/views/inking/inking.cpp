#include "workshop/views/inking/inking.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/inking/inking.h"
#include "workshop/picking/picking.h"
#include "workshop/views/code/code.h"
#include "workshop/views/coding/coding.h"
#include "workshop/views/picker/picker.h"
#include "workshop/views/settings/settings.h"
#include "workshop/views/inspector/inspector.h"
#include "gui/widgets/viewport/viewport.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/check/check.h"
#include "gui/layout/layout.h"
#include "stock/math/scalar/scalar.h"

void workshop::views_inking ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const int32_t sizes [ 10 ] = { 10, 11, 12, 13, 14, 15, 16, 18, 20, 24 };
	stock::list < stock::text > options;
	int32_t picked = -1;

	views_settings_row ( made, "code size row", "Text size", "Ctrl and the wheel over the code change it too" );

	for ( int32_t one : sizes )
		options.push ( stock::writer ( ).number ( one ).add ( " pixels" ).take ( ) );

	int32_t at = ui.nodes.count ( );

	if ( gui::choice ( ui, "code size", stock::writer ( ).number ( static_cast < int32_t > ( made.code_paint.text ) ).add ( " pixels" ).take ( ).get ( ), options, picked ) && picked >= 0 && picked < 10 )
		wanted = action_line ( "code_text_size" ).number ( "size", sizes [ picked ] ).take ( );

	ui.nodes [ at ].want_width = views_settings_control_width ( made );
	gui::end ( ui );

	views_settings_row ( made, "code colors row", "Colors", "A set to start from; each color can be changed below" );
	options.clear ( );
	picked = -1;

	for ( int32_t i = 0; i < COLORING_SCHEMES; i++ )
		options.push ( stock::text ( inking_scheme_title ( i ) ) );

	at = ui.nodes.count ( );

	if ( gui::choice ( ui, "code colors", inking_scheme_title ( made.code_paint.scheme ), options, picked ) && picked >= 0 && picked < COLORING_SCHEMES )
		wanted = action_line ( "code_colors_use" ).text ( "set", inking_scheme ( picked ) ).take ( );

	ui.nodes [ at ].want_width = views_settings_control_width ( made );
	gui::end ( ui );

	float advance = 0.0f;
	float line = 0.0f;

	views_code_metrics ( made, advance, line );

	int32_t sample = gui::viewport ( ui, "code sample", views_inking_sample, &made );

	ui.nodes [ sample ].grow = 0.0f;
	ui.nodes [ sample ].want_height = line * static_cast < float > ( INKING_SAMPLE_LINES ) + made.look.space * 2.0f;
	gui::label ( ui, made.dark ? "Colors for the dark theme" : "Colors for the light theme", gui::tone::TEXT_DIM );

	for ( int32_t tone = 0; tone < COLORING_TONES; tone++ )
		views_inking_row ( made, tone, wanted );

	gui::row ( ui, "code colors tools", made.look.space );

	int32_t reset = ui.nodes.count ( );

	if ( gui::button ( ui, "Reset colors and size" ) )
		wanted = stock::text ( "code_colors_reset" );

	gui::with_icon ( ui, reset, gui::glyph::UNDO );
	gui::end ( ui );

}

void workshop::views_inking_row ( shell& made, int32_t tone, stock::text& wanted ) {

	gui::context& ui = made.ui;
	float shade [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	double rgba [ 4 ];
	stock::text typed;
	stock::text key = stock::writer ( ).add ( "code color " ).add ( inking_name ( tone ) ).take ( );
	bool chosen = made.code_paint.colors [ made.dark ? 0 : 1 ] [ tone ] != 0;

	views_coding_color ( made, static_cast < code_tone > ( tone ), shade );

	for ( int32_t a = 0; a < 4; a++ )
		rgba [ a ] = static_cast < double > ( shade [ a ] );

	int32_t row = gui::row ( ui, key.get ( ), made.look.space );

	gui::align ( ui, row, gui::node_align::CENTER );

	int32_t called = gui::label ( ui, inking_title ( tone ), gui::tone::TEXT );

	ui.nodes [ called ].want_width = INKING_NAME;

	int32_t swatch = gui::swatch ( ui, "code color swatch", shade, INKING_SWATCH, tone );

	if ( ui.nodes [ swatch ].hovered )
		made.cursor = SHELL_CURSOR_HAND;

	if ( ui.pointer.down && !ui.was_down && ui.nodes [ swatch ].hovered )
		views_inspector_toggle_picker ( made, key );

	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "code color field", picking_hex ( rgba ).get ( ), typed, tone ) ) && !typed.empty ( ) )
		wanted = views_inking_line ( made, tone, typed );

	ui.nodes [ field ].want_width = INKING_FIELD;

	if ( chosen && shell_icon_tool ( made, "Back to the set's color", "code_color", gui::glyph::UNDO, gui::tone::NONE ) )
		wanted = views_inking_line ( made, tone, stock::text ( ) );

	gui::end ( ui );

	if ( !made.picking.open || !( made.picking.key == key ) )
		return;

	if ( made.picking.active != PICKING_NONE )
		picking_to_rgba ( made.picking, rgba );

	if ( views_picker ( made, rgba ) == PICKER_DONE )
		wanted = views_inking_line ( made, tone, picking_hex ( rgba ) );

}

stock::text workshop::views_inking_line ( const shell& made, int32_t tone, const stock::text& color ) {

	return action_line ( "code_color" ).text ( "kind", inking_name ( tone ) ).text ( "color", color ).text ( "theme", made.dark ? "dark" : "light" ).take ( );

}

void workshop::views_inking_sample ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	const shell& made = *static_cast < shell* > ( given );
	const char* words [ INKING_SAMPLE_LINES ] = {
		"#include \"game.h\"",
		"",
		"void game::jump ( player& who, const lathe::tick& now ) {",
		"",
		"    float height = 2.5f; // how far up",
		"",
		"    if ( who.state == mode::GROUNDED )",
		"        who.speed.y = lathe::sqrt ( height * GRAVITY );",
		"}"
	};
	uint32_t face_id = 0;
	const fonts::face* font = views_code_font ( made, face_id );
	stock::list < stock::text > lines;
	stock::list < code_line > colors;
	float advance = 0.0f;
	float tall = 0.0f;

	graphics::canvas_rounded ( paint, x, y, width, height, made.look.radius, gui::style_color ( made.look, gui::tone::BACKGROUND ) );
	graphics::canvas_frame ( paint, x, y, width, height, made.look.radius, 1.0f, gui::style_color ( made.look, gui::tone::BORDER ) );

	if ( !font )
		return;

	for ( const char* one : words )
		lines.push ( stock::text ( one ) );

	coloring_lines ( lines, &made.code.index.names, colors );
	views_code_metrics ( made, advance, tall );

	for ( int32_t row = 0; row < colors.count ( ); row++ ) {

		for ( const code_run& run : colors [ row ].runs ) {

			float color [ 4 ] = { };
			float left = x + made.look.space + static_cast < float > ( run.from ) * advance;

			if ( left + static_cast < float > ( run.to - run.from ) * advance > x + width - made.look.space )
				break;

			views_coding_color ( made, run.tone, color );
			views_code_text ( paint, *font, face_id, made.code_paint.text, lines [ row ].get ( ) + run.from, run.to - run.from, left, y + made.look.space + static_cast < float > ( row ) * tall, color );

		}

	}

}