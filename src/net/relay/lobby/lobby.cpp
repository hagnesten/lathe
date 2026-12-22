#include "net/relay/lobby/lobby.h"
#include "net/relay/rooms/rooms.h"
#include "os/random/entropy/entropy.h"
#include "stock/memory/bytes/bytes.h"

net::lobby::~lobby ( ) {

	lobby_close ( *this );

}

bool net::lobby_open ( lobby& of, const os::net_address& relay, uint64_t game, int64_t now ) {

	os::socket_error failed = os::socket_error::NONE;
	os::net_address at = os::address_is_loopback ( relay ) ? os::address_loopback ( relay.family, 0 ) : os::address_every ( relay.family, 0 );

	lobby_close ( of );

	if ( !os::entropy_fill ( &of.salt, sizeof ( of.salt ) ) || !wire_open_socket ( of.on, at, failed ) ) {

		lobby_fail ( of, failed == os::socket_error::NONE ? ROOMS_NO_RANDOM : os::socket_error_name ( failed ) );

		return false;

	}

	of.relay = relay;
	of.game = game;
	of.heard = now;

	return true;

}

void net::lobby_look ( lobby& of, const os::net_address& relay, uint64_t game, int64_t now ) {

	if ( !lobby_open ( of, relay, game, now ) )
		return;

	of.state = lobby_state::LOOKING;
	lobby_ask ( of, now );

}

void net::lobby_seek ( lobby& of, const os::net_address& relay, uint64_t game, const relay_wish& wish, int64_t now ) {

	if ( !lobby_open ( of, relay, game, now ) )
		return;

	of.state = lobby_state::SEEKING;
	of.wish = wish;
	lobby_ask ( of, now );

}

void net::lobby_ask ( lobby& of, int64_t now ) {

	lobby_put ( of, of.state == lobby_state::SEEKING ? note_kind::SEEK : note_kind::LOOK );
	of.asking = true;
	of.asked = now;

}

void net::lobby_put ( lobby& of, note_kind kind ) {

	note made;
	stock::list < uint8_t > bytes;

	made.kind = kind;
	made.salt = of.salt;
	made.game = of.game;
	made.first = of.first;
	made.wish = of.wish;
	stock::bytes_copy ( made.check, of.check, NOTES_SECRET_BYTES );
	notes_write ( made, bytes );
	wire_put ( of.on, of.relay, bytes.data ( ), bytes.count ( ) );

}

void net::lobby_hear ( lobby& of, const note& given, int64_t now ) {

	of.heard = now;

	if ( given.kind == note_kind::REFUSED )
		lobby_fail ( of, notes_refusal_name ( given.refusal ) );

	if ( given.kind == note_kind::CHECK ) {

		stock::bytes_copy ( of.check, given.check, NOTES_SECRET_BYTES );
		lobby_ask ( of, now );

	}

	if ( of.state == lobby_state::SEEKING && given.kind == note_kind::WAITING )
		of.waiting = given.number;

	if ( of.state == lobby_state::SEEKING && given.kind == note_kind::MATCHED ) {

		of.state = lobby_state::MATCHED;
		of.hosting = given.hosting;
		of.asking = false;
		notes_code_say ( given.code, of.code );

	}

	if ( of.state == lobby_state::SEEKING || given.kind != note_kind::LISTED || !of.asking || given.first != of.first )
		return;

	of.coming.add ( given.cards.data ( ), given.cards.count ( ) );

	if ( given.number > of.first && of.coming.count ( ) + NOTES_CARDS_MOST <= LOBBY_CARDS_MOST ) {

		of.first = given.number;
		lobby_ask ( of, now );

		return;

	}

	of.found = stock::move ( of.coming );
	of.coming.clear ( );
	of.first = 0;
	of.asking = false;
	of.state = lobby_state::LISTED;

}

void net::lobby_update ( lobby& of, int64_t now ) {

	uint8_t room [ LOBBY_ROOM ] = { };
	int32_t got = 0;
	os::net_address from;
	note given;

	for ( int32_t taken = 0; taken < LOBBY_RECEIVES_MOST && of.on.kind != wire_kind::NONE && wire_receive ( of.on, room, LOBBY_ROOM, got, from ); taken++ )
		if ( os::address_same ( from, of.relay ) && notes_read ( room, got, given ) && given.salt == of.salt )
			lobby_hear ( of, given, now );

	if ( of.state == lobby_state::LISTED && !of.asking && now - of.asked >= LOBBY_LOOK_EVERY ) {

		of.heard = now;
		lobby_ask ( of, now );

	}

	if ( !of.asking )
		return;

	if ( now - of.heard > LOBBY_QUIET_MOST )
		lobby_fail ( of, notes_refusal_name ( note_refusal::NO_ANSWER ) );
	else if ( now - of.asked >= ( of.state == lobby_state::SEEKING ? LOBBY_SEEK_EVERY : LOBBY_ASK_EVERY ) )
		lobby_ask ( of, now );

}

void net::lobby_fail ( lobby& of, const char* why ) {

	lobby_close ( of );
	of.state = lobby_state::FAILED;
	of.problem = stock::text ( why );

}

void net::lobby_close ( lobby& of ) {

	if ( of.state == lobby_state::SEEKING || of.state == lobby_state::MATCHED )
		lobby_put ( of, note_kind::UNSEEK );

	wire_close ( of.on );
	of.waiting = 0;
	of.state = lobby_state::CLOSED;
	of.found.clear ( );
	of.coming.clear ( );
	of.first = 0;
	of.asking = false;
	of.problem = stock::text ( );
	stock::bytes_zero ( of.check, NOTES_SECRET_BYTES );

}