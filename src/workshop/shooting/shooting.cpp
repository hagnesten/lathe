#include "workshop/shooting/shooting.h"
#include "workshop/docking/docking.h"
#include "workshop/playing/playing.h"

void workshop::shooting_register ( action_registry& registry ) {

	stock::text why;
	action_definition made;

	made.journaled = false;
	made.name = stock::text ( "network_shots" );
	made.title = stock::text ( "List shots" );
	made.description = stock::text ( "Lists the newest rays cast for a player in a networked game: when each was fired, what the player saw it hit, what the server hit, how far back the server looked, and why the two differ if they do." );
	made.menu = stock::text ( "Play/List shots" );
	made.keywords = stock::text ( "network shots hits lag compensation rewind server client" );
	made.needs = ACTION_NEEDS_PLAY_WORLD;
	made.arguments.push ( actions_argument ( "count", argument_kind::WHOLE, "How many to list", false, SHOOTING_LISTED ) );
	made.arguments [ 0 ].least = 1.0;
	made.arguments [ 0 ].most = SHOTS_KEPT;
	made.run = shooting_list;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.name = stock::text ( "network_shot" );
	made.title = stock::text ( "Show a shot" );
	made.description = stock::text ( "Picks one shot of a networked game in the Network view, which draws what its player saw over what the server saw." );
	made.menu = stock::text ( "Play/Show a shot" );
	made.arguments.push ( actions_argument ( "tick", argument_kind::WHOLE, "The tick it was fired in", true, nullptr ) );
	made.arguments.push ( actions_argument ( "player", argument_kind::WHOLE, "The player who fired it", true, nullptr ) );
	made.arguments.push ( actions_argument ( "order", argument_kind::WHOLE, "Which of the player's shots in that tick, from 1", false, "1" ) );
	made.run = shooting_pick;
	actions_register ( registry, made, why );

}

bool workshop::shooting_list ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.network || !at.network->running ) {

		out.message = stock::text ( "no networked game is playing" );

		return false;

	}

	stock::list < shot_row > rows;
	stock::writer lines;
	int64_t count = playing_whole ( given.get ( "count" ) );

	shooting_rows ( *at.network, rows );

	for ( int32_t i = 0; i < rows.count ( ) && i < count; i++ ) {

		if ( i > 0 )
			lines.letter ( '\n' );

		shooting_describe ( *at.network, rows [ i ], lines );

	}

	out.message = stock::writer ( ).number ( rows.count ( ) ).add ( rows.count ( ) == 1 ? " shot kept" : " shots kept" ).take ( );
	out.value = lines.take ( );

	return true;

}

bool workshop::shooting_pick ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.network || !at.network->running ) {

		out.message = stock::text ( "no networked game is playing" );

		return false;

	}

	net::shot wanted;
	stock::list < shot_row > rows;
	int64_t player = playing_whole ( given.get ( "player" ) ) - 1;

	wanted.tick = playing_whole ( given.get ( "tick" ) );
	wanted.slot = player >= 0 && player < at.network->guests.count ( ) ? at.network->guests [ static_cast < int32_t > ( player ) ]->session.slot : -1;
	wanted.order = static_cast < int32_t > ( playing_whole ( given.get ( "order" ) ) ) - 1;
	shooting_rows ( *at.network, rows );

	for ( const shot_row& row : rows ) {

		if ( !shooting_same ( shooting_shot ( row ), wanted ) )
			continue;

		stock::writer said;

		shooting_describe ( *at.network, row, said );
		at.network->picked = wanted;
		out.message = said.take ( );

		if ( at.layout )
			dock_show ( *at.layout, static_cast < int32_t > ( dock_view::NETWORK ) );

		return true;

	}

	out.message = stock::text ( "no shot kept was fired by that player in that tick; network_shots lists them" );

	return false;

}

void workshop::shooting_rows ( const network_play& of, stock::list < shot_row >& out ) {

	out.clear ( );

	if ( !of.running )
		return;

	for ( const net::shot& ruled : of.served->server.shots.kept ) {

		shot_row row;

		row.ruled = &ruled;

		for ( const match::joined* guest : of.guests )
			if ( guest->session.slot == ruled.slot )
				row.seen = net::shots_match ( guest->session.shots, ruled );

		if ( row.seen )
			row.verdict = net::shots_judge ( *row.seen, &ruled, of.served->server.tick );
		else
			row.verdict.ruling = net::shot_ruling::UNMATCHED;

		out.push ( row );

	}

	for ( const match::joined* guest : of.guests ) {

		for ( const net::shot& seen : guest->session.shots.kept ) {

			if ( net::shots_match ( of.served->server.shots, seen ) )
				continue;

			shot_row row;

			row.seen = &seen;
			row.verdict = net::shots_judge ( seen, nullptr, of.served->server.tick );
			out.push ( row );

		}

	}

	for ( int32_t i = 1; i < out.count ( ); i++ ) {

		shot_row row = out [ i ];
		const net::shot& one = shooting_shot ( row );
		double when = static_cast < double > ( one.tick ) + static_cast < double > ( one.moment );
		int32_t to = i;

		for ( ; to > 0; to-- ) {

			const net::shot& before = shooting_shot ( out [ to - 1 ] );

			if ( static_cast < double > ( before.tick ) + static_cast < double > ( before.moment ) >= when )
				break;

			out [ to ] = out [ to - 1 ];

		}

		out [ to ] = row;

	}

}

int32_t workshop::shooting_picked ( const network_play& of, const stock::list < shot_row >& rows ) {

	for ( int32_t i = 0; i < rows.count ( ); i++ )
		if ( shooting_same ( shooting_shot ( rows [ i ] ), of.picked ) )
			return i;

	return rows.empty ( ) ? -1 : 0;

}

const net::shot& workshop::shooting_shot ( const shot_row& row ) {

	return row.ruled ? *row.ruled : *row.seen;

}

bool workshop::shooting_same ( const net::shot& a, const net::shot& b ) {

	return a.tick == b.tick && a.slot == b.slot && a.order == b.order;

}

void workshop::shooting_when ( const shot_row& row, stock::writer& out ) {

	const net::shot& one = shooting_shot ( row );

	out.fixed ( static_cast < double > ( one.tick ) + static_cast < double > ( one.moment ), 2 );

}

void workshop::shooting_saw ( const network_play& of, const shot_row& row, stock::writer& out ) {

	shooting_hit ( of, row.seen, out );

	if ( row.seen && row.seen->asked )
		out.add ( " (not predicted)" );

}

void workshop::shooting_hit ( const network_play& of, const net::shot* one, stock::writer& out ) {

	if ( !one )
		out.letter ( '-' );
	else if ( !one->hit )
		out.add ( "Nothing" );
	else if ( one->owner >= 0 )
		out.add ( "Player " ).number ( networking_player ( of, one->owner ) + 1 );
	else
		out.add ( one->net != 0 ? "An object" : "The level" );

}

void workshop::shooting_rewound ( const network_play& of, const shot_row& row, stock::writer& out ) {

	if ( row.ruled )
		out.fixed ( net::shots_rewound ( *row.ruled ) * of.served->server.step * 1000.0, 0 ).add ( " ms" );
	else
		out.letter ( '-' );

}

void workshop::shooting_result ( const network_play& of, const shot_row& row, stock::writer& out ) {

	switch ( row.verdict.ruling ) {

		case net::shot_ruling::WAITING:
			out.add ( "Waiting for the server" );
			break;

		case net::shot_ruling::AGREED:
			out.add ( "Agreed" );
			break;

		case net::shot_ruling::UNMATCHED:
			out.add ( row.ruled ? "The player's view is no longer kept" : "The server fired no such shot" );
			break;

		case net::shot_ruling::TOO_OLD:
			out.add ( "The player saw " ).fixed ( row.verdict.apart * of.served->server.step * 1000.0, 0 ).add ( " ms further back than the server keeps" );
			break;

		case net::shot_ruling::SHOOTER_APART:
			out.add ( "The shooter was " ).fixed ( row.verdict.apart, 2 ).add ( " m away on the server" );
			break;

		case net::shot_ruling::TARGET_APART:
			out.add ( "The target was " ).fixed ( row.verdict.apart, 2 ).add ( " m away on the server" );
			break;

		case net::shot_ruling::OTHER:
			out.add ( "Something else was in the way" );
			break;

	}

}

void workshop::shooting_describe ( const network_play& of, const shot_row& row, stock::writer& out ) {

	const net::shot& one = shooting_shot ( row );

	out.add ( "tick " );
	shooting_when ( row, out );
	out.add ( ", player " ).number ( networking_player ( of, one.slot ) + 1 ).add ( ", shot " ).number ( one.order + 1 ).add ( ": saw " );
	shooting_saw ( of, row, out );
	out.add ( ", server hit " );
	shooting_hit ( of, row.ruled, out );
	out.add ( ", rewound " );
	shooting_rewound ( of, row, out );
	out.add ( "; " );
	shooting_result ( of, row, out );

}