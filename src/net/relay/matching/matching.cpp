#include "net/relay/matching/matching.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void net::matching_seek ( relay& of, const note& asked, const os::net_address& from, int64_t now, stock::list < relay_sent >& out ) {

	if ( !rooms_proven ( of, asked, from, now, out ) )
		return;

	note_refusal refused = matching_add ( of, asked, from, now );

	if ( refused != note_refusal::NONE ) {

		rooms_refuse ( of, asked, refused, from, out );

		return;

	}

	const relay_seeker& one = of.seekers [ *of.seekers_at.find ( { from } ) ];
	note answer;

	answer.salt = asked.salt;
	answer.kind = note_kind::WAITING;
	answer.number = static_cast < uint16_t > ( matching_waiting ( of, one ) );

	if ( one.hosting || ( one.matched > 0 && rooms_find ( of, one.code ) >= 0 ) ) {

		answer.kind = note_kind::MATCHED;
		answer.hosting = one.hosting;
		stock::bytes_copy ( answer.code, one.code, NOTES_CODE_LETTERS );

	}

	rooms_put ( answer, from, out );

}

net::note_refusal net::matching_add ( relay& of, const note& asked, const os::net_address& from, int64_t now ) {

	if ( asked.version != NOTES_VERSION )
		return note_refusal::VERSION;

	if ( const int32_t* known = of.seekers_at.find ( { from } ) ) {

		if ( of.seekers [ *known ].salt == asked.salt ) {

			of.seekers [ *known ].heard = now;

			return note_refusal::NONE;

		}

		matching_drop ( of, *known );

	}

	os::net_address source = rooms_source ( from );
	int32_t mine = 0;

	for ( const relay_seeker& one : of.seekers )
		mine += os::address_same ( rooms_source ( one.at ), source ) ? 1 : 0;

	if ( mine >= MATCHING_EACH_MOST || of.seekers.count ( ) >= MATCHING_SEEKERS_MOST )
		return note_refusal::RELAY_FULL;

	relay_seeker made;

	made.at = from;
	made.salt = asked.salt;
	made.game = asked.game;
	made.wish = asked.wish;
	made.since = now;
	made.heard = now;
	of.seekers_at.set ( { from }, of.seekers.count ( ) );
	of.seekers.push ( made );

	return note_refusal::NONE;

}

void net::matching_leave ( relay& of, const note& given, const os::net_address& from ) {

	const int32_t* known = of.seekers_at.find ( { from } );

	if ( known && of.seekers [ *known ].salt == given.salt )
		matching_drop ( of, *known );
	else
		of.counters.malformed++;

}

void net::matching_drop ( relay& of, int32_t at ) {

	of.seekers_at.remove ( { of.seekers [ at ].at } );
	of.seekers.remove_fast ( at );

	if ( at < of.seekers.count ( ) )
		of.seekers_at.set ( { of.seekers [ at ].at }, at );

}

int32_t net::matching_waiting ( const relay& of, const relay_seeker& like ) {

	int32_t count = 0;

	for ( const relay_seeker& one : of.seekers )
		count += one.matched == 0 && one.game == like.game && one.wish.kind == like.wish.kind && one.wish.players == like.wish.players ? 1 : 0;

	return count;

}

void net::matching_expire ( relay& of, int64_t now ) {

	for ( int32_t i = of.seekers.count ( ) - 1; i >= 0; i-- ) {

		relay_seeker& one = of.seekers [ i ];
		bool unopened = one.matched > 0 && now - one.matched > MATCHING_OPEN_MOST && rooms_find ( of, one.code ) < 0;

		if ( now - one.heard > MATCHING_SILENT_MOST || ( unopened && one.hosting ) )
			matching_drop ( of, i );
		else if ( unopened )
			one.matched = 0;

	}

}

bool net::matching_same ( const match_party& a, const match_party& b ) {

	return a.game == b.game && a.wish.kind == b.wish.kind && a.wish.players == b.wish.players;

}

void net::matching_parties ( relay& of, stock::list < match_party >& out ) {

	stock::list < int32_t > order;

	for ( int32_t i = 0; i < of.seekers.count ( ); i++ )
		if ( of.seekers [ i ].matched == 0 )
			order.push ( i );

	stock::sort_stable ( order, [ & ] ( int32_t a, int32_t b ) {

		return of.seekers [ a ].since < of.seekers [ b ].since;

	} );

	for ( int32_t at : order ) {

		relay_seeker& one = of.seekers [ at ];
		match_party alone;

		alone.game = one.game;
		alone.wish = one.wish;
		alone.since = one.since;
		one.party = -1;

		for ( int32_t p = 0; p < out.count ( ) && one.wish.group != 0 && one.party < 0; p++ )
			if ( matching_same ( out [ p ], alone ) && out [ p ].wish.group == one.wish.group && out [ p ].wish.group_players == one.wish.group_players && out [ p ].members < one.wish.group_players )
				one.party = p;

		if ( one.party < 0 ) {

			one.party = out.count ( );
			out.push ( alone );

		}

		match_party& with = out [ one.party ];

		with.members++;
		with.skills += one.wish.skill;
		with.wish.reach = stock::min ( with.wish.reach, one.wish.reach );

	}

}

int64_t net::matching_apart ( const match_party& a, const match_party& b ) {

	int64_t apart = a.skills / a.members - b.skills / b.members;

	return apart < 0 ? -apart : apart;

}

int64_t net::matching_reach ( const match_party& of, int64_t now ) {

	return static_cast < int64_t > ( of.wish.reach ) * ( MATCHING_REACH_MILLISECONDS + ( now - of.since ) / 1000000 ) / MATCHING_REACH_MILLISECONDS;

}

bool net::matching_gather ( const stock::list < match_party >& parties, int32_t first, int64_t now, stock::list < int32_t >& out ) {

	const match_party& oldest = parties [ first ];
	int32_t players = oldest.members;
	int32_t near = oldest.members;
	stock::list < int32_t > others;

	for ( int32_t p = first + 1; p < parties.count ( ); p++ ) {

		const match_party& one = parties [ p ];

		if ( one.placed || one.members != one.wish.group_players || !matching_same ( one, oldest ) || matching_apart ( one, oldest ) > stock::min ( matching_reach ( one, now ), matching_reach ( oldest, now ) ) )
			continue;

		others.push ( p );
		near += one.members;

	}

	out.push ( first );

	if ( near < oldest.wish.players )
		return false;

	stock::sort_stable ( others, [ & ] ( int32_t a, int32_t b ) {

		return matching_apart ( parties [ a ], oldest ) < matching_apart ( parties [ b ], oldest );

	} );

	for ( int32_t p : others ) {

		if ( players + parties [ p ].members > oldest.wish.players )
			continue;

		players += parties [ p ].members;
		out.push ( p );

	}

	return players == oldest.wish.players;

}

net::relay_room* net::matching_server ( relay& of, const match_party& match, int64_t now ) {

	for ( relay_room& one : of.rooms )
		if ( one.listed && one.game == match.game && one.card.kind == match.wish.kind && one.card.kind != 0 && one.card.players == 0 && one.card.most >= match.wish.players && now >= one.promised )
			return &one;

	return nullptr;

}

void net::matching_place ( relay& of, stock::list < match_party >& parties, const stock::list < int32_t >& chosen, int64_t now ) {

	relay_room* server = matching_server ( of, parties [ chosen [ 0 ] ], now );
	relay_seeker* host = nullptr;
	char code [ NOTES_CODE_LETTERS + 1 ] = { };

	for ( relay_seeker& one : of.seekers )
		if ( !server && one.matched == 0 && one.wish.may_host && chosen.has ( one.party ) && ( !host || one.since < host->since ) )
			host = &one;

	if ( !server && ( !host || !rooms_code ( of, code ) ) )
		return;

	if ( server ) {

		server->promised = now + MATCHING_OPEN_MOST;
		stock::bytes_copy ( code, server->code, NOTES_CODE_LETTERS );

	}

	for ( relay_seeker& one : of.seekers ) {

		if ( one.matched > 0 || !chosen.has ( one.party ) )
			continue;

		one.matched = now;
		one.hosting = &one == host;
		stock::bytes_copy ( one.code, code, NOTES_CODE_LETTERS );

	}

	for ( int32_t p : chosen )
		parties [ p ].placed = true;

}

void net::matching_update ( relay& of, int64_t now ) {

	stock::list < match_party > parties;

	if ( now - of.matched < MATCHING_EVERY )
		return;

	of.matched = now;
	matching_expire ( of, now );
	matching_parties ( of, parties );

	for ( int32_t p = 0; p < parties.count ( ); p++ ) {

		stock::list < int32_t > chosen;

		if ( !parties [ p ].placed && parties [ p ].members == parties [ p ].wish.group_players && matching_gather ( parties, p, now, chosen ) )
			matching_place ( of, parties, chosen, now );

	}

}