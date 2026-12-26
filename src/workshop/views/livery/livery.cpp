#include "workshop/views/livery/livery.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/livery/livery.h"
#include "workshop/picking/picking.h"
#include "workshop/views/inking/inking.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/picker/picker.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/layout/layout.h"
#include "stock/strings/writer/writer.h"

void workshop::views_livery ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;

	gui::label ( ui, made.dark ? "Colors for the dark theme" : "Colors for the light theme", gui::tone::TEXT_DIM );

	for ( int32_t part = 0; part < LIVERY_TONES; part++ )
		views_livery_row ( made, part, wanted );

	gui::row ( ui, "editor colors tools", made.look.space );

	int32_t reset = ui.nodes.count ( );

	if ( gui::button ( ui, "Reset editor colors" ) )
		wanted = stock::text ( "editor_colors_reset" );

	gui::with_icon ( ui, reset, gui::glyph::UNDO );
	gui::end ( ui );

}

void workshop::views_livery_row ( shell& made, int32_t part, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const int32_t at = static_cast < int32_t > ( livery_tone ( part ) );
	const float* shade = gui::style_color ( made.look, livery_tone ( part ) );
	double rgba [ 4 ] = { static_cast < double > ( shade [ 0 ] ), static_cast < double > ( shade [ 1 ] ), static_cast < double > ( shade [ 2 ] ), 1.0 };
	stock::text typed;
	stock::text key = stock::writer ( ).add ( "editor color " ).add ( livery_name ( part ) ).take ( );
	bool chosen = made.editor_paint.colors [ made.dark ? 0 : 1 ] [ at ] != 0;
	int32_t row = gui::row ( ui, key.get ( ), made.look.space );

	gui::align ( ui, row, gui::node_align::CENTER );

	int32_t called = gui::label ( ui, livery_title ( part ), gui::tone::TEXT );

	ui.nodes [ called ].want_width = INKING_NAME;

	int32_t swatch = gui::swatch ( ui, "editor color swatch", shade, INKING_SWATCH, part );

	if ( ui.nodes [ swatch ].hovered )
		made.cursor = SHELL_CURSOR_HAND;

	if ( ui.pointer.down && !ui.was_down && ui.nodes [ swatch ].hovered )
		views_inspector_toggle_picker ( made, key );

	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "editor color field", picking_hex ( rgba ).get ( ), typed, part ) ) && !typed.empty ( ) )
		wanted = views_livery_line ( made, part, typed );

	ui.nodes [ field ].want_width = INKING_FIELD;

	if ( chosen && shell_icon_tool ( made, "Back to Lathe's color", "editor_color", gui::glyph::UNDO, gui::tone::NONE ) )
		wanted = views_livery_line ( made, part, stock::text ( ) );

	gui::end ( ui );

	if ( !made.picking.open || !( made.picking.key == key ) )
		return;

	if ( made.picking.active != PICKING_NONE )
		picking_to_rgba ( made.picking, rgba );

	if ( views_picker ( made, rgba ) == PICKER_DONE )
		wanted = views_livery_line ( made, part, picking_hex ( rgba ) );

}

stock::text workshop::views_livery_line ( const shell& made, int32_t part, const stock::text& color ) {

	return action_line ( "editor_color" ).text ( "part", livery_name ( part ) ).text ( "color", color ).text ( "theme", made.dark ? "dark" : "light" ).take ( );

}