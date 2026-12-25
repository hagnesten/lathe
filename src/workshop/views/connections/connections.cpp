#include "workshop/views/connections/connections.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/codecs/hex/hex.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "workshop/views/network/network.h"

constinit const float workshop::connections_widths [ CONNECTIONS_CELLS ] = { 40.0f, 68.0f, 40.0f, 60.0f, 60.0f, 84.0f, 76.0f, 32.0f, 40.0f, 72.0f, 52.0f, 76.0f, 80.0f, 292.0f };

void workshop::views_connections ( shell& made ) {

	gui::context& ui = made.ui;
	const network_play& network = made.network;
	const stock::text heads [ CONNECTIONS_CELLS ] = { stock::text ( "Player" ), stock::text ( "Round trip" ), stock::text ( "Loss" ), stock::text ( "Up" ), stock::text ( "Down" ), stock::text ( "Drawn behind" ), stock::text ( "Corrections" ), stock::text ( "Lent" ), stock::text ( "Ahead" ), stock::text ( "Soft shapes" ), stock::text ( "Left out" ), stock::text ( "Odd timing" ), stock::text ( "Rights" ), stock::text ( "Encryption" ) };
	float whole = made.look.space * CONNECTIONS_CELLS;

	for ( float width : connections_widths )
		whole += width;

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
			cells [ 5 ] = stock::writer ( ).fixed ( one.behind * net::client_side_interval ( one ) * 1000.0, 0 ).add ( " ms" ).take ( );
			cells [ 6 ] = stock::writer ( ).number ( one.corrections ).take ( );
			cells [ 7 ] = stock::writer ( ).number ( lent ).take ( );
			cells [ 8 ] = stock::writer ( ).number ( one.ahead.bodies.count ( ) ).take ( );
			cells [ 9 ] = views_connections_soft ( one.mends );

			if ( one.slot >= 0 && one.slot < network.served->server.seats.count ( ) ) {

				const net::seat& seat = network.served->server.seats [ one.slot ];

				cells [ 10 ] = stock::writer ( ).number ( seat.watch.left_out ).take ( );
				cells [ 11 ] = stock::writer ( ).number ( seat.odd ).take ( );
				cells [ 12 ] = views_connections_rights ( seat.rights );

			}

			cells [ 13 ] = stock::writer ( ).add ( "ChaCha20-Poly1305, server key " ).add ( stock::hex_write ( server->script.server, PACKETS_KEY_BYTES ).part ( 0, CONNECTIONS_KEY_LETTERS ) ).take ( );

		} else {

			cells [ 13 ] = one.problem.empty ( ) ? stock::text ( "Joining" ) : one.problem;

		}

		views_connections_row ( made, key.get ( ), cells, gui::tone::TEXT );

	}

	gui::end ( ui );
	gui::end ( ui );
	gui::end ( ui );

}

stock::text workshop::views_connections_soft ( const net::mend_book& of ) {

	stock::writer made;
	float apart = 0.0f;

	for ( const net::mend_row& one : of.rows )
		apart = stock::max ( apart, one.apart );

	made.number ( of.rows.count ( ) );

	if ( !of.rows.empty ( ) )
		made.add ( ", " ).fixed ( static_cast < double > ( apart ) * 1000.0, 0 ).add ( " mm" );

	return made.take ( );

}

stock::text workshop::views_connections_rights ( const net::rights_held& of ) {

	stock::writer names;

	if ( of.every )
		return stock::text ( "every" );

	for ( const stock::text& one : of.names )
		names.add ( &one == &of.names [ 0 ] ? "" : ", " ).add ( one );

	return names.empty ( ) ? stock::text ( "none" ) : names.take ( );

}

void workshop::views_connections_row ( shell& made, const char* key, const stock::text* cells, gui::tone ink ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, key, made.look.space, made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].fill = ink == gui::tone::TEXT_DIM ? gui::tone::RAISED : gui::tone::NONE;
	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].want_height = made.look.control_height;

	for ( int32_t i = 0; i < CONNECTIONS_CELLS; i++ )
		views_network_cell ( made, cells [ i ].get ( ), connections_widths [ i ], i == CONNECTIONS_CELLS - 1 ? 1.0f : 0.0f, ink );

	gui::end ( ui );

}