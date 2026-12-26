#include "workshop/views/leftovers/leftovers.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/naming/naming.h"
#include "gui/paint/paint.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "world/leftovers/leftovers.h"
#include "stock/strings/writer/writer.h"

void workshop::views_leftovers ( shell& made, const world::world& in, world::entity one, stock::text& pending ) {

	const world::leftover_set* set = in.leftovers.sets.find ( world::leftovers_key ( one ) );
	gui::context& ui = made.ui;

	if ( !set )
		return;

	gui::column ( ui, LEFTOVERS_SECTION );

	int32_t header = gui::row ( ui, "header", made.look.space_small );

	ui.nodes [ header ].fill = gui::tone::RAISED;
	ui.nodes [ header ].inset = made.look.space;
	gui::size ( ui, header, 0.0f, INSPECTOR_HEADER );
	gui::align ( ui, header, gui::node_align::CENTER );

	int32_t heading = gui::label ( ui, "Values without code" );

	ui.nodes [ heading ].inset = PAINT_ARROW + made.look.space_small;
	gui::grow ( ui, heading, 1.0f );
	gui::keep_start ( ui, heading );
	gui::tip ( ui, heading, "The game's code has no such component or field now. They stay in the scene and go back in place when it does." );

	if ( !made.play.playing && shell_icon_tool ( made, "Drop these values", "leftovers_drop", gui::glyph::REMOVE, gui::tone::NONE ) )
		pending = action_line ( "leftovers_drop" ).entity ( "id", made.selected ).take ( );

	gui::end ( ui );

	int32_t body = gui::column ( ui, "body", INSPECTOR_ROW_GAP, INSPECTOR_BODY_PADDING );

	ui.nodes [ body ].inset = made.look.space - INSPECTOR_BODY_PADDING;

	stock::text group;

	for ( const world::leftover& line : set->lines ) {

		stock::text path = stock::writer ( ).add ( line.type ).letter ( '.' ).add ( line.field ).take ( );

		if ( !( line.type == group ) ) {

			int32_t owner = gui::label_name ( ui, naming_label ( line.type.get ( ) ).get ( ) );

			gui::size ( ui, owner, 0.0f, made.look.control_height );
			gui::keep_start ( ui, owner );
			ui.nodes [ owner ].inset = PAINT_ARROW + made.look.space_small;
			gui::tip ( ui, owner, line.type.get ( ) );
			group = line.type;

		}

		if ( line.field.empty ( ) )
			continue;

		int32_t row = gui::row ( ui, path.get ( ), made.look.space );

		gui::size ( ui, row, 0.0f, made.look.control_height );
		gui::align ( ui, row, gui::node_align::CENTER );

		int32_t name = gui::label_name ( ui, naming_label ( line.field.get ( ) ).get ( ), gui::tone::TEXT_DIM );

		gui::size ( ui, name, INSPECTOR_NAME_WIDTH, 0.0f );
		gui::keep_start ( ui, name );
		gui::tip ( ui, name, path.get ( ) );
		ui.nodes [ name ].inset = PAINT_ARROW + made.look.space_small;

		int32_t value = gui::label ( ui, line.values.get ( ), gui::tone::TEXT_DIM );

		gui::grow ( ui, value, 1.0f );
		gui::keep_start ( ui, value );
		gui::tip ( ui, value, line.values.get ( ) );
		gui::end ( ui );

	}

	gui::end ( ui );
	gui::end ( ui );

}