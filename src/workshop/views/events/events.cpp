#include "workshop/views/events/events.h"
#include "workshop/early/early.h"
#include "workshop/views/network/network.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"

void workshop::views_events ( shell& made ) {

	gui::context& ui = made.ui;
	stock::list < early_row > rows;
	int32_t head = gui::row ( ui, "events head", made.look.space, made.look.space_small );

	early_rows ( made.network, rows );
	gui::align ( ui, head, gui::node_align::CENTER );
	views_network_cell ( made, "Tick", NETWORK_TICK_WIDTH, 0.0f, gui::tone::TEXT_DIM );
	views_network_cell ( made, "Player", NETWORK_PLAYER_WIDTH, 0.0f, gui::tone::TEXT_DIM );
	views_network_cell ( made, "Event", EVENTS_NAME_WIDTH, 1.0f, gui::tone::TEXT_DIM );
	views_network_cell ( made, "Answer", EVENTS_NAME_WIDTH, 1.0f, gui::tone::TEXT_DIM );
	views_network_cell ( made, "After", NETWORK_REWOUND_WIDTH, 0.0f, gui::tone::TEXT_DIM );
	gui::end ( ui );
	gui::grow ( ui, gui::scroller ( ui, "events rows" ), 1.0f );

	for ( int32_t i = 0; i < rows.count ( ); i++ ) {

		net::guess_ruling ruling = rows [ i ].note->ruling;
		stock::writer cells [ 4 ];
		int32_t row = gui::row ( ui, stock::writer ( ).add ( "event " ).number ( i ).get ( ), made.look.space, made.look.space_small );

		gui::align ( ui, row, gui::node_align::CENTER );
		ui.nodes [ row ].want_height = made.look.control_height;
		cells [ 0 ].number ( rows [ i ].note->tick );
		cells [ 1 ].number ( rows [ i ].player + 1 );
		early_result ( rows [ i ], cells [ 2 ] );
		early_waited ( made.network, rows [ i ], cells [ 3 ] );
		views_network_cell ( made, cells [ 0 ].get ( ), NETWORK_TICK_WIDTH, 0.0f, gui::tone::TEXT );
		views_network_cell ( made, cells [ 1 ].get ( ), NETWORK_PLAYER_WIDTH, 0.0f, gui::tone::TEXT );
		views_network_cell ( made, early_event ( made.network, rows [ i ] ).get ( ), EVENTS_NAME_WIDTH, 1.0f, gui::tone::TEXT );
		views_network_cell ( made, cells [ 2 ].get ( ), EVENTS_NAME_WIDTH, 1.0f, ruling == net::guess_ruling::CONFIRMED || ruling == net::guess_ruling::WAITING ? gui::tone::TEXT_DIM : gui::tone::WARNING );
		views_network_cell ( made, cells [ 3 ].get ( ), NETWORK_REWOUND_WIDTH, 0.0f, gui::tone::TEXT_DIM );
		gui::end ( ui );

	}

	if ( rows.empty ( ) )
		gui::keep_start ( ui, gui::label ( ui, "No event marked guessed was sent to a player yet", gui::tone::TEXT_DIM ) );

	gui::end ( ui );

}