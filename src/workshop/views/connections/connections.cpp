#include "workshop/views/connections/connections.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/codecs/hex/hex.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "workshop/views/network/network.h"

void workshop::views_connections ( shell& made ) {

	gui::context& ui = made.ui;
	const network_play& network = made.network;
	const stock::text heads [ CONNECTIONS_CELLS ] = { stock::text ( "Player" ), stock::text ( "Round trip" ), stock::text ( "Loss" ), stock::text ( "Up" ), stock::text ( "Down" ), stock::text ( "Drawn behind" ), stock::text ( "Corrections" ), stock::text ( "Lent" ), stock::text ( "Encryption" ) };

	const float whole = NETWORK_PLAYER_WIDTH + CONNECTIONS_WIDTH * ( CONNECTIONS_CELLS - 2 ) + CONNECTIONS_KEY_WIDTH + made.look.space * CONNECTIONS_CELLS;
	int32_t across = gui::scroller_across ( ui, "connections across" );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ across ].id );

	gui::grow ( ui, across, 1.0f );

	int32_t table = gui::column ( ui, "connections table" );

	ui.nodes [ table ].want_width = before ? stock::max ( whole, before->width ) : whole;
	views_connections_row ( made, "connections head", heads, gui::tone::TEXT_DIM );
	gui::grow ( ui, gui::scroller ( ui, "connections rows" ), 1.0f );

	for ( int32_t i = 0; i < network.guests.count ( ); i++ ) {

		const net::client_side& one = network.guests [ i ]->session;
		const net::link* server = net::endpoint_link ( one.link, 0 );
		stock::writer key;
		stock::text cells [ CONNECTIONS_CELLS ];
		int32_t lent = 0;

		for ( const net::lent_entity& each : network.served->server.lent )
			lent += each.slot == one.slot ? 1 : 0;

		key.add ( "connection " ).number ( i );
		cells [ 0 ] = stock::writer ( ).number ( i + 1 ).take ( );

		if ( server && server->state == net::link_state::CONNECTED ) {

			cells [ 1 ] = stock::writer ( ).fixed ( static_cast < double > ( net::rtt_value ( server->rtt ) ) / 1.0e6, 0 ).add ( " ms" ).take ( );
			cells [ 2 ] = stock::writer ( ).fixed ( server->rtt.loss * 100.0, 1 ).add ( "%" ).take ( );
			cells [ 3 ] = stock::writer ( ).fixed ( server->rates.sent_rate / 1000.0, 1 ).add ( " KB/s" ).take ( );
			cells [ 4 ] = stock::writer ( ).fixed ( server->rates.received_rate / 1000.0, 1 ).add ( " KB/s" ).take ( );
			cells [ 5 ] = stock::writer ( ).fixed ( one.behind * one.step * 1000.0, 0 ).add ( " ms" ).take ( );
			cells [ 6 ] = stock::writer ( ).number ( one.corrections ).take ( );
			cells [ 7 ] = stock::writer ( ).number ( lent ).take ( );
			cells [ 8 ] = stock::writer ( ).add ( "ChaCha20-Poly1305, server key " ).add ( stock::hex_write ( server->script.server, PACKETS_KEY_BYTES ).part ( 0, CONNECTIONS_KEY_LETTERS ) ).take ( );

		} else {

			cells [ 8 ] = one.problem.empty ( ) ? stock::text ( "Joining" ) : one.problem;

		}

		views_connections_row ( made, key.get ( ), cells, gui::tone::TEXT );

	}

	gui::end ( ui );
	gui::end ( ui );
	gui::end ( ui );

}

void workshop::views_connections_row ( shell& made, const char* key, const stock::text* cells, gui::tone ink ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, key, made.look.space, made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].want_height = made.look.control_height;

	for ( int32_t i = 0; i < CONNECTIONS_CELLS; i++ )
		views_network_cell ( made, cells [ i ].get ( ), i == 0 ? NETWORK_PLAYER_WIDTH : CONNECTIONS_WIDTH, i == CONNECTIONS_CELLS - 1 ? 1.0f : 0.0f, ink );

	gui::end ( ui );

}