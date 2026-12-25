#include "workshop/early/early.h"
#include "workshop/playing/playing.h"

void workshop::early_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "network_events",
			.title = "List guessed events",
			.description = "Lists the newest events a player's game showed before the server had run the tick, such as hit markers: which were confirmed, which were withdrawn, and which the server sent that had not been guessed.",
			.menu = "Play/Network/List guessed events",
			.keywords = "network hit marker guessed confirmed withdrawn missed early server client",
			.needs = ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = early_list,
			.arguments = {
				{ .name = "count", .kind = argument_kind::WHOLE, .tip = "How many to list", .fallback = EARLY_LISTED, .least = 1.0, .most = GUESSING_KEPT }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::early_list ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.network || !at.network->running ) {

		out.message = stock::text ( "no networked game is playing" );

		return false;

	}

	stock::list < early_row > rows;
	stock::writer lines;
	int64_t count = playing_whole ( given.get ( "count" ) );

	early_rows ( *at.network, rows );

	for ( int32_t i = 0; i < rows.count ( ) && i < count; i++ ) {

		lines.add ( i > 0 ? "\n" : "" ).add ( "tick " ).number ( rows [ i ].note->tick ).add ( ", player " ).number ( rows [ i ].player + 1 ).add ( ", " ).add ( early_event ( *at.network, rows [ i ] ) ).add ( ": " );
		early_result ( rows [ i ], lines );
		lines.add ( ", " );
		early_waited ( *at.network, rows [ i ], lines );

	}

	out.message = stock::writer ( ).number ( rows.count ( ) ).add ( rows.count ( ) == 1 ? " event kept" : " events kept" ).take ( );
	out.value = lines.take ( );

	return true;

}

void workshop::early_rows ( const network_play& of, stock::list < early_row >& out ) {

	stock::list < int32_t > left;

	out.clear ( );

	for ( const match::joined* guest : of.guests )
		left.push ( guest->session.events.guesses.notes.count ( ) );

	for ( ;; ) {

		early_row next;

		for ( int32_t i = 0; i < of.guests.count ( ); i++ ) {

			const net::guess_note* one = left [ i ] > 0 ? &of.guests [ i ]->session.events.guesses.notes [ left [ i ] - 1 ] : nullptr;

			if ( one && ( !next.note || one->tick > next.note->tick ) )
				next = { one, i };

		}

		if ( !next.note )
			return;

		left [ next.player ]--;
		out.push ( next );

	}

}

const stock::text& workshop::early_event ( const network_play& of, const early_row& row ) {

	return of.guests [ row.player ]->session.replicas.catalog.events [ row.note->event ].name;

}

void workshop::early_result ( const early_row& row, stock::writer& out ) {

	switch ( row.note->ruling ) {

		case net::guess_ruling::WAITING:
			out.add ( "Waiting for the server" );
			break;
		case net::guess_ruling::CONFIRMED:
			out.add ( "Confirmed" );
			break;
		case net::guess_ruling::WITHDRAWN:
			out.add ( "Withdrawn" );
			break;
		case net::guess_ruling::SENT:
			out.add ( "Not guessed, sent by the server" );
			break;

	}

}

void workshop::early_waited ( const network_play& of, const early_row& row, stock::writer& out ) {

	if ( row.note->ruling == net::guess_ruling::WAITING )
		out.letter ( '-' );
	else
		out.fixed ( static_cast < double > ( row.note->answered - row.note->tick ) * net::server_side_interval ( of.served->server ) * 1000.0, 0 ).add ( " ms" );

}