#include "workshop/views/guesses/guesses.h"
#include "workshop/views/network/network.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/strings/writer/writer.h"

void workshop::views_guesses ( shell& made, bool narrow ) {

	gui::context& ui = made.ui;
	const network_play& network = made.network;
	stock::list < guess_row > rows;
	stock::text picking;
	bool started = ui.pointer.down && !ui.was_down;

	guessing_rows ( network, network.guesses_all, rows );

	int32_t picked = guessing_picked ( network, rows );
	int32_t parts = gui::row ( ui, "guess parts", made.look.space );

	gui::grow ( ui, parts, 1.0f );
	ui.nodes [ parts ].axis = narrow ? gui::node_axis::COLUMN : gui::node_axis::ROW;

	int32_t list = gui::column ( ui, "guess ticks" );

	gui::size ( ui, list, narrow ? 0.0f : 1.0f, narrow ? 1.0f : 0.0f );
	gui::grow ( ui, list, NETWORK_LIST_SHARE );

	int32_t head = gui::row ( ui, "guess head", made.look.space, made.look.space_small );

	gui::align ( ui, head, gui::node_align::CENTER );
	views_network_cell ( made, "Tick", NETWORK_TICK_WIDTH, 0.0f, gui::tone::TEXT_DIM );
	views_network_cell ( made, "Player", NETWORK_PLAYER_WIDTH, 0.0f, gui::tone::TEXT_DIM );
	views_network_cell ( made, "Furthest off", GUESSES_FIELD_WIDTH, 1.0f, gui::tone::TEXT_DIM );
	views_network_cell ( made, "Result", GUESSES_FIELD_WIDTH, 2.0f, gui::tone::TEXT_DIM );
	gui::end ( ui );
	gui::grow ( ui, gui::scroller ( ui, "guess rows" ), 1.0f );

	for ( int32_t i = 0; i < rows.count ( ); i++ ) {

		const net::traced_tick& one = *rows [ i ].told;
		const net::traced_field* worst = net::tracing_worst ( network.guests [ rows [ i ].player ]->session.replicas.catalog, one );
		stock::writer cells [ 4 ];
		int32_t row = gui::row ( ui, stock::writer ( ).add ( "guess " ).number ( one.tick ).letter ( ' ' ).number ( rows [ i ].player ).get ( ), made.look.space, made.look.space_small );
		bool hovered = ui.nodes [ row ].hovered;

		gui::align ( ui, row, gui::node_align::CENTER );
		ui.nodes [ row ].radius = made.look.radius;
		ui.nodes [ row ].fill = picked == i ? gui::tone::ACCENT_SOFT : hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
		ui.nodes [ row ].want_height = made.look.control_height;
		cells [ 0 ].number ( one.tick );
		cells [ 1 ].number ( rows [ i ].player + 1 );
		guessing_result ( rows [ i ], cells [ 3 ] );

		if ( worst )
			guessing_field ( network, rows [ i ], *worst, cells [ 2 ] );
		else
			cells [ 2 ].letter ( '-' );

		views_network_cell ( made, cells [ 0 ].get ( ), NETWORK_TICK_WIDTH, 0.0f, gui::tone::TEXT );
		views_network_cell ( made, cells [ 1 ].get ( ), NETWORK_PLAYER_WIDTH, 0.0f, gui::tone::TEXT );
		views_network_cell ( made, cells [ 2 ].get ( ), GUESSES_FIELD_WIDTH, 1.0f, gui::tone::TEXT );
		views_network_cell ( made, cells [ 3 ].get ( ), GUESSES_FIELD_WIDTH, 2.0f, one.ruling == net::trace_ruling::RIGHT ? gui::tone::TEXT_DIM : gui::tone::WARNING );
		gui::end ( ui );

		if ( started && hovered && !gui::nodes_over_block ( ui ) )
			picking = stock::writer ( ).add ( "network_guess tick=" ).number ( one.tick ).add ( " player=" ).number ( rows [ i ].player + 1 ).take ( );

	}

	if ( rows.empty ( ) )
		gui::keep_start ( ui, gui::label ( ui, network.guesses_all ? "The server has not answered yet" : "Every tick was guessed right", gui::tone::TEXT_DIM ) );

	gui::end ( ui );
	gui::end ( ui );

	int32_t shown = gui::column ( ui, "guess picked" );

	gui::size ( ui, shown, narrow ? 0.0f : 1.0f, narrow ? 1.0f : 0.0f );
	gui::grow ( ui, shown, NETWORK_PICTURE_SHARE );
	views_guesses_fields ( made, rows, picked );
	gui::end ( ui );
	gui::end ( ui );

	if ( !picking.empty ( ) )
		shell_act ( made, picking.get ( ) );

}

void workshop::views_guesses_fields ( shell& made, const stock::list < guess_row >& rows, int32_t picked ) {

	gui::context& ui = made.ui;
	int32_t head = gui::row ( ui, "guess fields head", made.look.space, made.look.space_small );

	gui::align ( ui, head, gui::node_align::CENTER );
	views_network_cell ( made, "Field", GUESSES_FIELD_WIDTH, 1.0f, gui::tone::TEXT_DIM );
	views_network_cell ( made, "Guessed", GUESSES_VALUE_WIDTH, 1.0f, gui::tone::TEXT_DIM );
	views_network_cell ( made, "Server", GUESSES_VALUE_WIDTH, 1.0f, gui::tone::TEXT_DIM );
	views_network_cell ( made, "Off by", GUESSES_VALUE_WIDTH, 1.0f, gui::tone::TEXT_DIM );
	gui::end ( ui );
	gui::grow ( ui, gui::scroller ( ui, "guess fields" ), 1.0f );

	for ( int32_t i = 0; picked >= 0 && i < rows [ picked ].told->fields.count ( ); i++ ) {

		const net::traced_field& one = rows [ picked ].told->fields [ i ];
		const gui::tone ink = one.close ? gui::tone::TEXT_DIM : gui::tone::TEXT;
		stock::writer cells [ 4 ];
		int32_t row = gui::row ( ui, "guess field", made.look.space, made.look.space_small, i );

		gui::align ( ui, row, gui::node_align::CENTER );
		ui.nodes [ row ].want_height = made.look.control_height;
		guessing_field ( made.network, rows [ picked ], one, cells [ 0 ] );
		guessing_values ( made.network, rows [ picked ], one, cells [ 1 ], cells [ 2 ], cells [ 3 ] );
		views_network_cell ( made, cells [ 0 ].get ( ), GUESSES_FIELD_WIDTH, 1.0f, ink );

		for ( int32_t k = 1; k < 4; k++ )
			views_network_cell ( made, cells [ k ].get ( ), GUESSES_VALUE_WIDTH, 1.0f, k == 3 && !one.close ? gui::tone::WARNING : ink );

		gui::end ( ui );

	}

	if ( picked >= 0 && rows [ picked ].told->fields.empty ( ) )
		gui::keep_start ( ui, gui::label ( ui, "No field differs", gui::tone::TEXT_DIM ) );

	gui::end ( ui );

}