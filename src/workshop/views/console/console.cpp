#include "workshop/views/console/console.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"

void workshop::views_console ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "console", gui::tone::PANEL, made.look.space_small, made.look.space );

	gui::grow ( ui, box, 1.0f );

	int32_t lines = gui::scroller ( ui, "lines", made.look.space_small );

	if ( made.log.count ( ) != made.log_seen ) {

		ui.nodes [ lines ].scroll = NODES_FAR;
		made.log_seen = made.log.count ( );

	}

	if ( made.log.empty ( ) )
		gui::label ( ui, "Nothing has happened yet", gui::tone::TEXT_DIM );

	for ( int32_t i = 0; i < made.log.count ( ); i++ )
		gui::label ( ui, made.log [ i ].get ( ), i + 1 == made.log.count ( ) ? gui::tone::TEXT : gui::tone::TEXT_DIM, i );

	gui::end ( ui );
	gui::end ( ui );

}