#include "workshop/unseen/unseen.h"
#include "workshop/naming/naming.h"
#include "stock/strings/writer/writer.h"

void workshop::unseen_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "network_hidden",
			.title = "List who is hidden",
			.description = "Lists, for each player of the networked game being played, who the server leaves out of what it sends that player and the wall in between.",
			.menu = "Play/Network/List who is hidden",
			.keywords = "network sight wall cheat hidden visibility relevance",
			.needs = ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = unseen_list
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::unseen_list ( action_context& at, const action_values&, action_result& out ) {

	if ( !at.network || !at.network->running ) {

		out.message = stock::text ( "no networked game is playing" );

		return false;

	}

	stock::list < unseen_row > rows;
	stock::writer lines;

	unseen_rows ( *at.network, rows );

	for ( int32_t i = 0; i < rows.count ( ); i++ )
		lines.add ( i > 0 ? "\n" : "" ).add ( "player " ).number ( rows [ i ].player + 1 ).add ( " is not sent " ).add ( unseen_name ( *at.network, rows [ i ].entity ) ).add ( ", behind " ).add ( unseen_wall ( *at.network, rows [ i ].wall ) );

	out.message = rows.empty ( ) ? stock::text ( "every player is sent everyone" ) : stock::writer ( ).number ( rows.count ( ) ).add ( " hidden" ).take ( );
	out.value = lines.take ( );

	return true;

}

void workshop::unseen_rows ( const network_play& of, stock::list < unseen_row >& out ) {

	const net::publisher& from = of.served->server.replicas;

	out.clear ( );

	for ( int32_t i = 0; i < of.guests.count ( ); i++ ) {

		int32_t slot = of.guests [ i ]->session.slot;

		if ( slot < 0 || slot >= from.viewers.count ( ) )
			continue;

		for ( int32_t row = 0; row < from.entities.count ( ); row++ ) {

			int32_t wall = net::publisher_hidden_by ( from, slot, row );

			if ( wall != SIGHT_NONE )
				out.push ( { i, from.viewers [ slot ].row, row, wall } );

		}

	}

}

stock::text workshop::unseen_name ( const network_play& of, int32_t entity ) {

	const net::published& one = of.served->server.replicas.entities [ entity ];

	if ( one.owner >= 0 )
		return stock::writer ( ).add ( "Player " ).number ( networking_player ( of, one.owner ) + 1 ).take ( );

	return naming_title ( *of.served->server.in, one.local );

}

stock::text workshop::unseen_wall ( const network_play& of, int32_t wall ) {

	return naming_title ( *of.served->server.in, of.served->server.replicas.sight.walls [ wall ].who );

}