#include "workshop/views/pins/pins.h"
#include "workshop/naming/naming.h"
#include "gui/paint/paint.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/menu/menu.h"
#include "stock/strings/writer/writer.h"
#include "world/lines/lines.h"

bool workshop::views_pins_holds ( const shell& made, const world::type_record& record, const world::field_record& field ) {

	return !made.pins.drawing && !made.pins.fields.empty ( ) && made.pins.fields.find ( pinning_key ( record.name, field.name ) ) >= 0;

}

void workshop::views_pins ( shell& made, const world::world& in, world::entity one, inspector_keying& keying, stock::text& pending ) {

	gui::context& ui = made.ui;
	stock::list < int32_t > types;
	stock::list < int32_t > fields;

	for ( const stock::text& key : made.pins.fields ) {

		int32_t type = -1;
		int32_t field = -1;

		if ( !pinning_known ( in, key, type, field ) || type == in.types.pattern_member || type == in.types.switched_off || !world::scene_saved ( in, type ) || !world::world_has ( in, one, type ) )
			continue;

		if ( made.chosen.count ( ) > 1 && !views_inspector_shared ( made, in, type ) )
			continue;

		types.push ( type );
		fields.push ( field );

	}

	if ( types.empty ( ) )
		return;

	gui::column ( ui, "pinned fields" );

	int32_t header = gui::row ( ui, "header", made.look.space_small );
	bool pressed = ui.pointer.down && !ui.was_down && ui.nodes [ header ].hovered;

	ui.nodes [ header ].fill = gui::tone::RAISED;
	ui.nodes [ header ].inset = made.look.space;
	gui::size ( ui, header, 0.0f, INSPECTOR_HEADER );
	gui::align ( ui, header, gui::node_align::CENTER );
	gui::icon ( ui, "fold", made.pins.folded ? gui::glyph::RIGHT : gui::glyph::DOWN, PAINT_ARROW, gui::tone::TEXT_DIM );

	int32_t heading = gui::label ( ui, "Pinned" );

	gui::grow ( ui, heading, 1.0f );
	gui::keep_start ( ui, heading );
	gui::end ( ui );

	if ( !made.pins.folded ) {

		int32_t body = gui::column ( ui, "body", INSPECTOR_ROW_GAP, INSPECTOR_BODY_PADDING );

		ui.nodes [ body ].inset = made.look.space - INSPECTOR_BODY_PADDING;
		made.pins.drawing = true;

		for ( int32_t i = 0; i < types.count ( ); i++ ) {

			const world::type_record& record = in.types.types [ types [ i ] ];
			const uint8_t* cell = world::world_read ( in, one, types [ i ] );

			gui::column ( ui, record.name.get ( ), INSPECTOR_ROW_GAP, 0.0f, i );

			if ( cell )
				views_inspector_field ( made, in, one, types [ i ], record.fields [ fields [ i ] ], cell, keying, pending );

			gui::end ( ui );

		}

		made.pins.drawing = false;
		gui::end ( ui );

	}

	gui::end ( ui );

	if ( pressed )
		made.pins.folded = !made.pins.folded;

}

void workshop::views_pins_ask ( shell& made, const world::type_record& record, const world::field_record& field, int32_t row ) {

	gui::context& ui = made.ui;

	if ( !ui.pointer.right || ui.was_right || !ui.nodes [ row ].hovered )
		return;

	made.pins.open = true;
	made.pins.x = ui.pointer.x;
	made.pins.y = ui.pointer.y;
	made.pins.picked = pinning_key ( record.name, field.name );

}

void workshop::views_pins_menu ( shell& made ) {

	gui::context& ui = made.ui;

	if ( !made.pins.open )
		return;

	int32_t found = made.pins.fields.find ( made.pins.picked );
	stock::text picked;
	int32_t drop = gui::overlay ( ui, "pins menu", made.pins.x, made.pins.y, 0.0f, 0.0f, gui::tone::RAISED );

	ui.nodes [ drop ].padding = made.look.space_small;
	gui::blocking ( ui, drop );
	gui::size ( ui, gui::column ( ui, "least" ), MENU_LEAST_WIDTH, 0.0f );
	gui::end ( ui );

	if ( gui::menu_item ( ui, "pin", found < 0 ? "Pin to the top" : "Unpin", "", true ) )
		picked = action_line ( "field_pin" ).text ( "field", made.pins.picked ).text ( "pin", found < 0 ? "on" : "off" ).take ( );

	if ( found >= 0 && gui::menu_item ( ui, "up", "Move up", "", found > 0 ) )
		picked = action_line ( "field_pin" ).text ( "field", made.pins.picked ).number ( "at", found - 1 ).take ( );

	if ( found >= 0 && gui::menu_item ( ui, "down", "Move down", "", found + 1 < made.pins.fields.count ( ) ) )
		picked = action_line ( "field_pin" ).text ( "field", made.pins.picked ).number ( "at", found + 1 ).take ( );

	gui::end ( ui );

	if ( picked.empty ( ) )
		return;

	made.pins.open = false;
	shell_act ( made, picked.get ( ) );

}