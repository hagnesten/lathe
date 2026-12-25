#include "workshop/guessing/guessing.h"
#include "workshop/docking/docking.h"
#include "workshop/naming/naming.h"
#include "workshop/playing/playing.h"

void workshop::guessing_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "network_guesses",
			.title = "List guesses",
			.description = "Lists the newest ticks for which the server answered what a player's game had guessed of its own entity: which field was wrong, what was guessed, what the server had, and how far the correction moved the player.",
			.menu = "Play/Network/List guesses",
			.keywords = "network prediction misprediction correction reconcile rollback server client",
			.needs = ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = guessing_list,
			.arguments = {
				{ .name = "count", .kind = argument_kind::WHOLE, .tip = "How many to list", .fallback = GUESSING_LISTED, .least = 1.0, .most = TRACING_KEPT },
				{ .name = "all", .kind = argument_kind::TRUTH, .tip = "true lists the ticks that were guessed right too", .fallback = "false" }
			}
		},
		{
			.name = "network_guess",
			.title = "Show a guess",
			.description = "Picks one tick of a player in the Network view, which lists every field that differed from the server.",
			.menu = "Play/Network/Show a guess",
			.keywords = "network prediction misprediction correction reconcile rollback server client",
			.needs = ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = guessing_pick,
			.arguments = {
				{ .name = "tick", .kind = argument_kind::WHOLE, .tip = "The tick", .required = true },
				{ .name = "player", .kind = argument_kind::WHOLE, .tip = "The player whose game guessed", .required = true }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::guessing_list ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.network || !at.network->running ) {

		out.message = stock::text ( "no networked game is playing" );

		return false;

	}

	stock::list < guess_row > rows;
	stock::writer lines;
	bool all = stock::equal ( given.get ( "all" ), "true" );
	int64_t count = playing_whole ( given.get ( "count" ) );

	guessing_rows ( *at.network, all, rows );

	for ( int32_t i = 0; i < rows.count ( ) && i < count; i++ ) {

		if ( i > 0 )
			lines.letter ( '\n' );

		guessing_describe ( *at.network, rows [ i ], lines );

	}

	out.message = stock::writer ( ).number ( rows.count ( ) ).add ( rows.count ( ) == 1 ? " tick" : " ticks" ).add ( all ? " kept" : " guessed wrong" ).take ( );
	out.value = lines.take ( );

	return true;

}

bool workshop::guessing_pick ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.network || !at.network->running ) {

		out.message = stock::text ( "no networked game is playing" );

		return false;

	}

	int64_t tick = playing_whole ( given.get ( "tick" ) );
	int64_t player = playing_whole ( given.get ( "player" ) ) - 1;
	guess_row row;

	if ( player >= 0 && player < at.network->guests.count ( ) )
		row.told = net::tracing_at ( at.network->guests [ static_cast < int32_t > ( player ) ]->session.traced, tick );

	if ( !row.told ) {

		out.message = stock::text ( "the server's answer to that player for that tick is not kept; network_guesses all=true lists them" );

		return false;

	}

	stock::writer said;

	row.player = static_cast < int32_t > ( player );
	guessing_describe ( *at.network, row, said );
	out.message = said.take ( );
	at.network->page = network_page::GUESSES;
	at.network->guesses_all = at.network->guesses_all || row.told->ruling == net::trace_ruling::RIGHT;
	at.network->guess_tick = tick;
	at.network->guess_player = row.player;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::NETWORK ) );

	return true;

}

void workshop::guessing_rows ( const network_play& of, bool all, stock::list < guess_row >& out ) {

	stock::list < int32_t > left;

	out.clear ( );

	for ( const match::joined* guest : of.guests )
		left.push ( guest->session.traced.kept.count ( ) );

	for ( ;; ) {

		guess_row next;

		for ( int32_t i = 0; i < of.guests.count ( ); i++ ) {

			const net::traced_tick* one = left [ i ] > 0 ? &of.guests [ i ]->session.traced.kept [ left [ i ] - 1 ] : nullptr;

			if ( one && ( !next.told || one->tick > next.told->tick ) )
				next = { one, i };

		}

		if ( !next.told )
			return;

		left [ next.player ]--;

		if ( all || next.told->ruling != net::trace_ruling::RIGHT )
			out.push ( next );

	}

}

int32_t workshop::guessing_picked ( const network_play& of, const stock::list < guess_row >& rows ) {

	for ( int32_t i = 0; i < rows.count ( ); i++ )
		if ( rows [ i ].told->tick == of.guess_tick && rows [ i ].player == of.guess_player )
			return i;

	return rows.empty ( ) ? -1 : 0;

}

void workshop::guessing_part ( const network_play& of, const guess_row& row, stock::writer& out ) {

	const net::client_side& session = of.guests [ row.player ]->session;
	world::entity one = net::ids_local ( session.replicas.ids, row.told->net );

	if ( one.valid ( ) )
		out.add ( naming_title ( *session.in, one ) ).add ( ": " );

}

void workshop::guessing_field ( const network_play& of, const guess_row& row, const net::traced_field& one, stock::writer& out ) {

	const net::client_side& session = of.guests [ row.player ]->session;

	guessing_part ( of, row, out );
	net::tracing_name ( session.in->types, session.replicas.catalog.types [ one.type ], one.field, out );

}

void workshop::guessing_values ( const network_play& of, const guess_row& row, const net::traced_field& one, stock::writer& guessed, stock::writer& told, stock::writer& apart ) {

	const net::net_field& field = of.guests [ row.player ]->session.replicas.catalog.types [ one.type ].fields [ one.field ];

	net::tracing_value ( field, one.guessed, guessed );
	net::tracing_value ( field, one.told, told );

	if ( field.codec == net::net_codec::BOOLEAN || field.codec == net::net_codec::ENTITY )
		apart.letter ( '-' );
	else if ( field.codec == net::net_codec::INTEGER )
		apart.number ( one.guessed - one.told );
	else
		apart.fixed ( net::tracing_apart ( field, one.guessed, one.told ), 3 ).add ( field.codec == net::net_codec::ROTATION ? " degrees" : "" );

}

void workshop::guessing_result ( const guess_row& row, stock::writer& out ) {

	switch ( row.told->ruling ) {

		case net::trace_ruling::RIGHT:
			out.add ( "Right" );
			break;

		case net::trace_ruling::WRONG:
			out.add ( "Moved " ).fixed ( row.told->moved, 3 ).add ( " m, " ).number ( row.told->again ).add ( row.told->again == 1 ? " tick run again" : " ticks run again" );
			break;

		case net::trace_ruling::OTHER_PARTS:
			out.add ( "The server's has other components" );
			break;

		case net::trace_ruling::OTHER_PARENT:
			out.add ( "The server has it under another parent" );
			break;

		case net::trace_ruling::OTHER_ACTION:
			out.add ( "The server's animator was elsewhere" );
			break;

		case net::trace_ruling::NOT_GUESSED:
			out.add ( "The server was ahead of the player's game" );
			break;

	}

}

void workshop::guessing_describe ( const network_play& of, const guess_row& row, stock::writer& out ) {

	const net::traced_field* worst = net::tracing_worst ( of.guests [ row.player ]->session.replicas.catalog, *row.told );

	out.add ( "tick " ).number ( row.told->tick ).add ( ", player " ).number ( row.player + 1 ).add ( ": " );

	if ( worst && row.told->ruling != net::trace_ruling::RIGHT ) {

		stock::writer cells [ 3 ];

		guessing_values ( of, row, *worst, cells [ 0 ], cells [ 1 ], cells [ 2 ] );
		guessing_field ( of, row, *worst, out );
		out.add ( " guessed " ).add ( cells [ 0 ].get ( ) ).add ( ", server " ).add ( cells [ 1 ].get ( ) ).add ( "; " );

	}

	guessing_result ( row, out );

}