#include "net/relay/rooms/rooms.h"
#include "net/relay/listing/listing.h"
#include "net/relay/matching/matching.h"
#include "net/transport/packets/packets.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/ciphers/sealing/sealing.h"

bool net::relay_key::operator == ( const relay_key& other ) const {

	return os::address_same ( at, other.at );

}

uint64_t net::hash_of ( const relay_key& key ) {

	return os::address_hash ( key.at );

}

bool net::rooms_start ( relay& of, const relay_settings& settings, stock::text& why ) {

	of = relay ( );
	of.settings = settings;
	of.rooms.resize ( settings.rooms_most );

	if ( settings.entropy ( of.secret, HANDSHAKE_SECRET_BYTES ) )
		return true;

	why = stock::text ( ROOMS_NO_RANDOM );

	return false;

}

os::net_address net::rooms_source ( const os::net_address& of ) {

	os::net_address made = os::address_moved ( of, 0 );

	made.scope = 0;

	if ( made.family == os::address_family::V6 )
		stock::bytes_zero ( made.bytes + 8, 8 );

	return made;

}

void net::rooms_put ( const note& made, const os::net_address& to, stock::list < relay_sent >& out ) {

	relay_sent sent;

	sent.to = to;
	notes_write ( made, sent.bytes );
	out.push ( stock::move ( sent ) );

}

int32_t net::rooms_find ( const relay& of, const char* code ) {

	for ( int32_t i = 0; i < of.rooms.count ( ); i++ )
		if ( of.rooms [ i ].open && stock::bytes_equal ( of.rooms [ i ].code, code, NOTES_CODE_LETTERS ) )
			return i;

	return -1;

}

bool net::rooms_code ( relay& of, char* out ) {

	do {

		int32_t letters = 0;

		while ( letters < NOTES_CODE_LETTERS ) {

			uint8_t drawn = 0;

			if ( !of.settings.entropy ( &drawn, 1 ) )
				return false;

			drawn &= 31;

			if ( drawn < NOTES_CODE_CHOICES )
				out [ letters++ ] = NOTES_CODE_FROM [ drawn ];

		}

	} while ( rooms_find ( of, out ) >= 0 );

	return true;

}

net::relay_tries* net::rooms_tries ( relay& of, const os::net_address& from, int64_t now ) {

	os::net_address source = rooms_source ( from );

	for ( int32_t i = of.tries.count ( ) - 1; i >= 0; i-- )
		if ( now - of.tries [ i ].since > ROOMS_TRIES_FOR )
			of.tries.remove_fast ( i );

	for ( relay_tries& one : of.tries )
		if ( os::address_same ( one.from, source ) )
			return &one;

	if ( of.tries.count ( ) >= ROOMS_SOURCES_MOST )
		return nullptr;

	of.tries.push ( { source, 0, 0, now } );

	return &of.tries.back ( );

}

bool net::rooms_sit ( relay& of, relay_spot at, const os::net_address& from, uint64_t salt, int64_t now ) {

	relay_seat made;

	made.taken = true;
	made.at = from;
	made.salt = salt;
	made.heard = now;
	made.told = now - ROOMS_TELL_EVERY;

	if ( !of.settings.entropy ( made.pass, NOTES_SECRET_BYTES ) || !of.settings.entropy ( made.pair, NOTES_SECRET_BYTES ) )
		return false;

	of.rooms [ at.room ].seats [ at.seat ] = made;
	of.spots.set ( { from }, at );

	return true;

}

void net::rooms_leave ( relay& of, relay_spot at ) {

	relay_room& room = of.rooms [ at.room ];

	if ( at.seat != ROOMS_HOST ) {

		of.spots.remove ( { room.seats [ at.seat ].at } );
		room.seats [ at.seat ] = relay_seat ( );

		return;

	}

	for ( const relay_seat& seat : room.seats )
		if ( seat.taken )
			of.spots.remove ( { seat.at } );

	room = relay_room ( );

}

bool net::rooms_back ( relay& of, const note& asked, const os::net_address& from, relay_spot& out ) {

	const uint8_t none [ NOTES_SECRET_BYTES ] = { };
	int32_t room = rooms_find ( of, asked.code );

	if ( room < 0 || stock::bytes_equal ( asked.pass, none, NOTES_SECRET_BYTES ) )
		return false;

	for ( int32_t s = 0; s < of.rooms [ room ].seats.count ( ); s++ ) {

		relay_seat& seat = of.rooms [ room ].seats [ s ];

		if ( !seat.taken || ( s == ROOMS_HOST ) != asked.hosting || !stock::sealing_same ( seat.pass, asked.pass, NOTES_SECRET_BYTES ) )
			continue;

		of.spots.remove ( { seat.at } );
		seat.at = from;
		seat.salt = asked.salt;
		seat.met = false;
		out = { room, s };
		of.spots.set ( { from }, out );

		return true;

	}

	return false;

}

net::note_refusal net::rooms_open ( relay& of, const note& asked, const os::net_address& from, int64_t now, relay_spot& out ) {

	os::net_address source = rooms_source ( from );
	int32_t mine = 0;
	int32_t free = -1;

	for ( int32_t i = 0; i < of.rooms.count ( ); i++ ) {

		if ( of.rooms [ i ].open )
			mine += os::address_same ( rooms_source ( of.rooms [ i ].seats [ ROOMS_HOST ].at ), source ) ? 1 : 0;
		else if ( free < 0 )
			free = i;

	}

	if ( free < 0 || mine >= of.settings.rooms_each )
		return note_refusal::RELAY_FULL;

	relay_room made;
	char kept [ NOTES_CODE_LETTERS + 1 ] = { };

	made.open = true;
	made.hidden = asked.hidden;
	made.allowance = static_cast < double > ( of.settings.room_rate );
	made.filled = now;
	made.seats.resize ( of.settings.guests_most + 1 );

	if ( notes_code_read ( asked.code, kept ) && rooms_find ( of, kept ) < 0 )
		stock::bytes_copy ( made.code, kept, NOTES_CODE_LETTERS );
	else if ( !rooms_code ( of, made.code ) )
		return note_refusal::RELAY_FULL;

	of.rooms [ free ] = stock::move ( made );
	out = { free, ROOMS_HOST };

	if ( !rooms_sit ( of, out, from, asked.salt, now ) ) {

		of.rooms [ free ] = relay_room ( );

		return note_refusal::RELAY_FULL;

	}

	of.counters.opened++;

	return note_refusal::NONE;

}

net::note_refusal net::rooms_join ( relay& of, const note& asked, const os::net_address& from, int64_t now, relay_spot& out ) {

	relay_tries* tried = rooms_tries ( of, from, now );

	if ( !tried || tried->wrong >= ROOMS_TRIES_MOST )
		return note_refusal::TOO_MANY_TRIES;

	int32_t room = rooms_find ( of, asked.code );

	if ( room < 0 ) {

		tried->wrong++;

		return note_refusal::NO_SUCH_CODE;

	}

	for ( int32_t s = ROOMS_HOST + 1; s < of.rooms [ room ].seats.count ( ); s++ ) {

		if ( of.rooms [ room ].seats [ s ].taken )
			continue;

		out = { room, s };

		return rooms_sit ( of, out, from, asked.salt, now ) ? note_refusal::NONE : note_refusal::RELAY_FULL;

	}

	return note_refusal::ROOM_FULL;

}

net::note_refusal net::rooms_seat ( relay& of, const note& asked, const os::net_address& from, int64_t now, relay_spot& out ) {

	if ( asked.version != NOTES_VERSION )
		return note_refusal::VERSION;

	if ( const relay_spot* known = of.spots.find ( { from } ) ) {

		out = *known;

		if ( of.rooms [ out.room ].seats [ out.seat ].salt == asked.salt )
			return note_refusal::NONE;

		rooms_leave ( of, out );

	}

	if ( rooms_back ( of, asked, from, out ) )
		return note_refusal::NONE;

	return asked.hosting ? rooms_open ( of, asked, from, now, out ) : rooms_join ( of, asked, from, now, out );

}

bool net::rooms_proven ( relay& of, const note& asked, const os::net_address& from, int64_t now, stock::list < relay_sent >& out ) {

	if ( handshake_token_fine ( of.secret, from, asked.salt, now, asked.check ) )
		return true;

	note answer;

	answer.kind = note_kind::CHECK;
	answer.salt = asked.salt;
	handshake_token ( of.secret, from, asked.salt, now / HANDSHAKE_WINDOW, answer.check );
	rooms_put ( answer, from, out );

	return false;

}

void net::rooms_refuse ( relay& of, const note& asked, note_refusal why, const os::net_address& from, stock::list < relay_sent >& out ) {

	note answer;

	answer.kind = note_kind::REFUSED;
	answer.salt = asked.salt;
	answer.refusal = why;
	of.counters.refused++;
	rooms_put ( answer, from, out );

}

void net::rooms_ask ( relay& of, const note& asked, const os::net_address& from, int64_t now, stock::list < relay_sent >& out ) {

	relay_spot at;

	if ( !rooms_proven ( of, asked, from, now, out ) )
		return;

	note_refusal refused = rooms_seat ( of, asked, from, now, at );

	if ( refused != note_refusal::NONE ) {

		rooms_refuse ( of, asked, refused, from, out );

		return;

	}

	note answer;
	relay_room& room = of.rooms [ at.room ];
	relay_seat& seat = room.seats [ at.seat ];

	seat.heard = now;
	answer.kind = note_kind::SEATED;
	answer.salt = asked.salt;
	answer.number = static_cast < uint16_t > ( at.seat );
	stock::bytes_copy ( answer.pass, seat.pass, NOTES_SECRET_BYTES );
	stock::bytes_copy ( answer.pair, seat.pair, NOTES_SECRET_BYTES );
	stock::bytes_copy ( answer.code, room.code, NOTES_CODE_LETTERS );

	if ( at.seat != ROOMS_HOST && !room.hidden )
		answer.place = room.seats [ ROOMS_HOST ].at;

	rooms_put ( answer, from, out );

}

void net::rooms_carry ( relay& of, const uint8_t* bytes, int32_t size, const os::net_address& from, int64_t now, stock::list < relay_sent >& out ) {

	const relay_spot* at = of.spots.find ( { from } );

	if ( !at || size <= NOTES_CARRY_BYTES || size > PACKETS_SIZE_MOST + NOTES_CARRY_BYTES ) {

		of.counters.malformed++;

		return;

	}

	relay_room& room = of.rooms [ at->room ];
	int32_t to = at->seat == ROOMS_HOST ? stock::read_le16 ( bytes + 1 ) : ROOMS_HOST;

	room.seats [ at->seat ].heard = now;

	if ( to == at->seat || to >= room.seats.count ( ) || !room.seats [ to ].taken ) {

		of.counters.malformed++;

		return;

	}

	double rate = static_cast < double > ( of.settings.room_rate );

	room.allowance = stock::min ( rate, room.allowance + rate * static_cast < double > ( now - room.filled ) / 1.0e9 );
	room.filled = now;

	if ( room.allowance < static_cast < double > ( size ) ) {

		of.counters.over++;

		return;

	}

	relay_sent sent;

	room.allowance -= static_cast < double > ( size );
	of.counters.carried++;
	of.counters.carried_bytes += size;
	sent.to = room.seats [ to ].at;
	sent.bytes.add ( bytes, size );
	stock::write_le16 ( sent.bytes.data ( ) + 1, static_cast < uint16_t > ( at->seat ) );
	out.push ( stock::move ( sent ) );

}

void net::rooms_take ( relay& of, const uint8_t* bytes, int32_t size, const os::net_address& from, int64_t now, stock::list < relay_sent >& out ) {

	note given;

	if ( size > 0 && bytes [ 0 ] == static_cast < uint8_t > ( note_kind::CARRY ) ) {

		rooms_carry ( of, bytes, size, from, now, out );

		return;

	}

	if ( !notes_read ( bytes, size, given ) ) {

		of.counters.malformed++;

		return;

	}

	if ( given.kind == note_kind::ASK ) {

		rooms_ask ( of, given, from, now, out );

		return;

	}

	if ( given.kind == note_kind::LOOK ) {

		listing_look ( of, given, from, now, out );

		return;

	}

	if ( given.kind == note_kind::SEEK ) {

		matching_seek ( of, given, from, now, out );

		return;

	}

	if ( given.kind == note_kind::UNSEEK ) {

		matching_leave ( of, given, from );

		return;

	}

	const relay_spot* known = of.spots.find ( { from } );
	relay_spot at = known ? *known : relay_spot ( );
	bool mine = known && of.rooms [ at.room ].seats [ at.seat ].salt == given.salt;

	if ( given.kind == note_kind::KEEP || given.kind == note_kind::CARD ) {

		note answer;

		answer.kind = mine ? note_kind::KEPT : note_kind::GONE;
		answer.salt = given.salt;
		rooms_put ( answer, from, out );

		if ( mine )
			of.rooms [ at.room ].seats [ at.seat ].heard = now;

		if ( mine && at.seat == ROOMS_HOST )
			listing_keep ( of.rooms [ at.room ], given );

		return;

	}

	if ( mine && given.kind == note_kind::LEAVE )
		rooms_leave ( of, at );
	else if ( mine && given.kind == note_kind::MET && at.seat == ROOMS_HOST && given.number < of.rooms [ at.room ].seats.count ( ) )
		of.rooms [ at.room ].seats [ given.number ].met = true;
	else
		of.counters.malformed++;

}

void net::rooms_update ( relay& of, int64_t now, stock::list < relay_sent >& out ) {

	matching_update ( of, now );

	for ( int32_t r = 0; r < of.rooms.count ( ); r++ ) {

		for ( int32_t s = 0; s < of.rooms [ r ].seats.count ( ); s++ ) {

			relay_room& room = of.rooms [ r ];
			relay_seat& seat = room.seats [ s ];

			if ( !seat.taken )
				continue;

			if ( now - seat.heard > ROOMS_IDLE_MOST ) {

				rooms_leave ( of, { r, s } );

				continue;

			}

			if ( s == ROOMS_HOST || seat.met || now - seat.told < ROOMS_TELL_EVERY )
				continue;

			note told;

			told.kind = note_kind::GUEST;
			told.salt = room.seats [ ROOMS_HOST ].salt;
			told.number = static_cast < uint16_t > ( s );
			stock::bytes_copy ( told.pair, seat.pair, NOTES_SECRET_BYTES );

			if ( !room.hidden )
				told.place = seat.at;

			seat.told = now;
			rooms_put ( told, room.seats [ ROOMS_HOST ].at, out );

		}

	}

}

int32_t net::rooms_count ( const relay& of ) {

	int32_t open = 0;

	for ( const relay_room& one : of.rooms )
		open += one.open ? 1 : 0;

	return open;

}

int32_t net::rooms_guests ( const relay& of ) {

	return of.spots.count ( ) - rooms_count ( of );

}