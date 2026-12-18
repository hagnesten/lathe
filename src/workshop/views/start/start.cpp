#include "workshop/views/start/start.h"
#include "workshop/starter/starter.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/strings/writer/writer.h"

void workshop::views_start ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t page = gui::row ( ui, "start", made.look.space, made.look.space );

	gui::grow ( ui, page, 1.0f );

	int32_t open = gui::panel ( ui, "open", gui::tone::PANEL, made.look.space_small, made.look.space );

	gui::grow ( ui, open, 1.0f );
	gui::label ( ui, "Open a project", gui::tone::TEXT_DIM );
	gui::scroller ( ui, "projects", made.look.space_small );

	if ( made.hub_entries.empty ( ) )
		gui::label ( ui, "No projects yet; make one on the right", gui::tone::TEXT_DIM );

	for ( int32_t i = 0; i < made.hub_entries.count ( ); i++ ) {

		const hub_entry& one = made.hub_entries [ i ];
		stock::writer row;

		row.add ( one.name ).add ( one.sample ? "   sample   " : "   " ).add ( one.place.empty ( ) ? one.path : one.place );

		if ( gui::selectable ( ui, row.get ( ), false, i ) )
			made.hub_choice = one.path;

	}

	gui::end ( ui );
	gui::end ( ui );
	views_start_new ( made );
	gui::end ( ui );

}

void workshop::views_start_new ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t side = gui::panel ( ui, "new", gui::tone::PANEL, made.look.space_small, made.look.space );
	stock::text typed;
	int32_t field = 0;
	bool entered = false;

	gui::size ( ui, side, START_NEW_WIDTH, 0.0f );
	gui::label ( ui, "New project", gui::tone::TEXT_DIM );
	gui::label ( ui, "A 2D starter with a player that moves", gui::tone::TEXT_DIM );
	field = ui.nodes.count ( );

	if ( gui::text_field ( ui, "project name", made.hub_name.get ( ), typed ) ) {

		made.hub_name = typed;
		entered = ui.keys.enter;

	}

	gui::field_hint ( ui, field, "Name" );
	gui::keep_end ( ui, gui::label ( ui, stock::text ( stock::writer ( ).add ( "In " ).add ( made.hub_folder ).get ( ) ).get ( ), gui::tone::TEXT_DIM ) );
	gui::row ( ui, "create row", made.look.space );
	gui::space ( ui, "gap", 1.0f );

	if ( gui::button ( ui, "Create" ) || entered ) {

		stock::text made_path;
		stock::text why;

		if ( made.hub_name.empty ( ) )
			shell_say ( made, "give the new project a name first" );
		else if ( starter_make ( made.hub_folder, made.hub_name, made_path, why ) )
			made.hub_choice = made_path;
		else
			shell_say ( made, why.get ( ) );

	}

	gui::end ( ui );
	gui::end ( ui );

}