#include "net/relay/listing/listing.h"
#include "stock/memory/bytes/bytes.h"

void net::listing_keep ( relay_room& room, const note& given ) {

	room.listed = given.kind == note_kind::CARD;

	if ( !room.listed )
		return;

	room.game = given.game;
	room.card = given.cards [ 0 ];
	stock::bytes_copy ( room.card.code, room.code, NOTES_CODE_LETTERS );

}

void net::listing_look ( relay& of, const note& asked, const os::net_address& from, int64_t now, stock::list < relay_sent >& out ) {

	if ( !rooms_proven ( of, asked, from, now, out ) )
		return;

	relay_tries* tried = rooms_tries ( of, from, now );
	bool often = !tried || tried->looks >= LISTING_LOOKS_MOST;

	if ( often || asked.version != NOTES_VERSION ) {

		rooms_refuse ( of, asked, often ? note_refusal::ASKED_TOO_OFTEN : note_refusal::VERSION, from, out );

		return;

	}

	note answer;
	int32_t at = asked.first;

	tried->looks++;
	answer.kind = note_kind::LISTED;
	answer.salt = asked.salt;
	answer.first = asked.first;

	for ( ; at < of.rooms.count ( ) && answer.cards.count ( ) < NOTES_CARDS_MOST; at++ )
		if ( of.rooms [ at ].listed && of.rooms [ at ].game == asked.game && !of.rooms [ at ].card.name.empty ( ) )
			answer.cards.push ( of.rooms [ at ].card );

	answer.number = static_cast < uint16_t > ( at < of.rooms.count ( ) ? at : 0 );
	rooms_put ( answer, from, out );

}