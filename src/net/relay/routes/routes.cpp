#include "net/relay/routes/routes.h"
#include "stock/ciphers/sealing/sealing.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

void net::routes_host ( route& of, const os::net_address& relay, bool hidden, const char* code, uint64_t salt, int64_t now ) {

	of = route ( );
	of.hosting = true;
	of.hidden = hidden;
	of.relay = relay;

	if ( !notes_code_read ( code, of.code ) )
		stock::bytes_zero ( of.code, NOTES_CODE_LETTERS );

	routes_ask ( of, salt, now );

}

bool net::routes_join ( route& of, const os::net_address& relay, const char* code, uint64_t salt, int64_t now ) {

	of = route ( );
	of.relay = relay;

	if ( !notes_code_read ( code, of.code ) )
		return false;

	routes_ask ( of, salt, now );

	return true;

}

void net::routes_list ( route& of, uint64_t game, const relay_card& card ) {

	of.card_new = of.card_new || !of.listed || game != of.game || !( card == of.card );
	of.listed = true;
	of.game = game;
	of.card = card;

}

void net::routes_ask ( route& of, uint64_t salt, int64_t now ) {

	of.state = route_state::ASKING;
	of.salt = salt;
	of.now = now;
	of.started = now;
	of.asked = now - ROUTES_ASK_EVERY;
	of.heard = now;
	of.kept = now;

}

os::net_address net::routes_address ( int32_t number ) {

	os::net_address made;

	made.family = os::address_family::V6;
	made.bytes [ 0 ] = 1;
	stock::write_be16 ( made.bytes + 14, static_cast < uint16_t > ( number ) );
	made.port = ROUTES_PORT;

	return made;

}

int32_t net::routes_number ( const os::net_address& of ) {

	if ( of.family != os::address_family::V6 || of.bytes [ 0 ] != 1 )
		return -1;

	int32_t number = stock::read_be16 ( of.bytes + 14 );

	return os::address_same ( routes_address ( number ), of ) ? number : -1;

}

bool net::routes_straight ( const route& of, int32_t number ) {

	return number >= 0 && number < of.peers.count ( ) && of.peers [ number ].answered > 0;

}

bool net::routes_send ( route& of, const os::net_address& to, const uint8_t* bytes, int32_t size, relay_sent& out ) {

	int32_t number = routes_number ( to );
	uint8_t head [ NOTES_CARRY_BYTES ] = { static_cast < uint8_t > ( note_kind::CARRY ) };

	if ( number < 0 || !of.seated )
		return false;

	if ( routes_straight ( of, number ) ) {

		of.sent_straight++;
		out.to = of.peers [ number ].straight;
		out.bytes.add ( bytes, size );

		return true;

	}

	of.sent_carried++;
	stock::write_le16 ( head + 1, static_cast < uint16_t > ( number ) );
	out.to = of.relay;
	out.bytes.add ( head, NOTES_CARRY_BYTES );
	out.bytes.add ( bytes, size );

	return true;

}

bool net::routes_take ( route& of, uint8_t* bytes, int32_t& size, os::net_address& from, stock::list < relay_sent >& out ) {

	if ( of.state == route_state::OFF )
		return true;

	if ( !notes_is ( bytes, size ) ) {

		for ( int32_t i = 0; i < of.peers.count ( ); i++ ) {

			if ( !of.peers [ i ].known || !os::address_same ( of.peers [ i ].place, from ) )
				continue;

			from = routes_address ( i );

			break;

		}

		return true;

	}

	bool relayed = os::address_same ( from, of.relay );

	if ( bytes [ 0 ] == static_cast < uint8_t > ( note_kind::CARRY ) ) {

		int32_t number = size > NOTES_CARRY_BYTES ? stock::read_le16 ( bytes + 1 ) : -1;

		if ( !relayed || number < 0 || number >= of.peers.count ( ) || !of.peers [ number ].known )
			return false;

		of.heard = of.now;
		size -= NOTES_CARRY_BYTES;
		stock::bytes_move ( bytes, bytes + NOTES_CARRY_BYTES, size );
		from = routes_address ( number );

		return true;

	}

	note given;

	if ( !notes_read ( bytes, size, given ) )
		return false;

	if ( given.kind == note_kind::PROBE || given.kind == note_kind::PROBED )
		routes_probe ( of, given, from, out );
	else if ( relayed && given.salt == of.salt )
		routes_hear ( of, given, out );

	return false;

}

void net::routes_hear ( route& of, const note& given, stock::list < relay_sent >& out ) {

	of.heard = of.now;

	if ( of.state == route_state::ASKING ) {

		if ( given.kind == note_kind::CHECK ) {

			stock::bytes_copy ( of.check, given.check, NOTES_SECRET_BYTES );
			of.asked = of.now - ROUTES_ASK_EVERY;

		}

		if ( given.kind == note_kind::REFUSED && !of.hosting ) {

			of.state = route_state::FAILED;
			of.refusal = given.refusal;

		}

		if ( given.kind == note_kind::REFUSED && of.hosting ) {

			of.state = of.seated ? route_state::ASKING : route_state::FAILED;
			of.refusal = given.refusal;

		}

		if ( given.kind == note_kind::SEATED ) {

			of.state = route_state::OPEN;
			of.seated = true;
			of.card_new = of.listed;
			of.refusal = note_refusal::NONE;
			of.number = given.number;
			stock::bytes_copy ( of.pass, given.pass, NOTES_SECRET_BYTES );
			stock::bytes_copy ( of.code, given.code, NOTES_CODE_LETTERS );

			if ( !of.hosting )
				routes_meet ( of, ROOMS_HOST, given.pair, given.place );

		}

		return;

	}

	if ( given.kind == note_kind::GONE )
		routes_ask ( of, stock::hash_bytes ( of.pass, NOTES_SECRET_BYTES, of.salt ), of.now );

	if ( given.kind != note_kind::GUEST || !of.hosting || given.number == ROOMS_HOST || given.number > ROUTES_GUESTS_MOST )
		return;

	note answer;

	routes_meet ( of, given.number, given.pair, given.place );
	answer.kind = note_kind::MET;
	answer.number = given.number;
	routes_put ( of, answer, out );

}

void net::routes_meet ( route& of, int32_t number, const uint8_t* pair, const os::net_address& place ) {

	if ( of.peers.count ( ) <= number )
		of.peers.resize ( number + 1 );

	route_peer& peer = of.peers [ number ];

	if ( peer.known && stock::bytes_equal ( peer.pair, pair, NOTES_SECRET_BYTES ) && os::address_same ( peer.place, place ) )
		return;

	peer = route_peer ( );
	peer.known = true;
	peer.place = place;
	peer.probing_since = of.now;
	peer.probed = of.now - ROUTES_PROBE_EVERY;
	stock::bytes_copy ( peer.pair, pair, NOTES_SECRET_BYTES );
	peer.salt = stock::hash_bytes ( pair, NOTES_SECRET_BYTES, of.salt );

}

void net::routes_probe ( route& of, const note& given, const os::net_address& from, stock::list < relay_sent >& out ) {

	int32_t at = of.hosting ? given.number : ROOMS_HOST;

	if ( at >= of.peers.count ( ) || !of.peers [ at ].known || of.peers [ at ].place.family == os::address_family::NONE || !stock::sealing_same ( of.peers [ at ].pair, given.pair, NOTES_SECRET_BYTES ) )
		return;

	route_peer& peer = of.peers [ at ];

	if ( given.kind == note_kind::PROBE ) {

		note answer = given;

		answer.kind = note_kind::PROBED;
		rooms_put ( answer, from, out );

		if ( !os::address_same ( peer.place, from ) ) {

			peer.place = from;
			peer.probing_since = of.now;

		}

		return;

	}

	if ( given.salt != peer.salt )
		return;

	peer.straight = from;
	peer.answered = of.now;

}

void net::routes_put ( const route& of, note& made, stock::list < relay_sent >& out ) {

	made.salt = of.salt;
	rooms_put ( made, of.relay, out );

}

void net::routes_update ( route& of, int64_t now, stock::list < relay_sent >& out ) {

	note made;

	of.now = now;

	if ( of.state == route_state::OFF || of.state == route_state::FAILED )
		return;

	if ( of.state == route_state::ASKING && !of.seated && now - of.started > ROUTES_ASK_MOST ) {

		of.state = route_state::FAILED;
		of.refusal = note_refusal::NO_ANSWER;

		return;

	}

	if ( of.state == route_state::ASKING && now - of.asked >= ROUTES_ASK_EVERY ) {

		made.kind = note_kind::ASK;
		made.hosting = of.hosting;
		made.hidden = of.hidden;
		stock::bytes_copy ( made.check, of.check, NOTES_SECRET_BYTES );
		stock::bytes_copy ( made.pass, of.pass, NOTES_SECRET_BYTES );
		stock::bytes_copy ( made.code, of.code, NOTES_CODE_LETTERS );
		of.asked = now;
		routes_put ( of, made, out );

	}

	if ( of.state == route_state::OPEN && now - of.heard > ROUTES_QUIET_MOST )
		routes_ask ( of, stock::hash_bytes ( of.pass, NOTES_SECRET_BYTES, of.salt ), now );

	if ( of.state == route_state::OPEN && now - of.kept >= ( of.card_new ? ROUTES_CARD_EVERY : ROUTES_KEEP_EVERY ) ) {

		made.kind = of.listed ? note_kind::CARD : note_kind::KEEP;
		made.game = of.game;
		made.cards.push ( of.card );
		of.card_new = false;
		of.kept = now;
		routes_put ( of, made, out );

	}

	for ( int32_t i = 0; i < of.peers.count ( ); i++ ) {

		route_peer& peer = of.peers [ i ];

		if ( peer.answered > 0 && now - peer.answered > ROUTES_STRAIGHT_MOST ) {

			peer.answered = 0;
			peer.probing_since = now;

		}

		bool straight = peer.answered > 0;

		if ( !peer.known || peer.place.family == os::address_family::NONE || ( !straight && now - peer.probing_since > ROUTES_PROBE_FOR ) || now - peer.probed < ( straight ? ROUTES_STRAIGHT_EVERY : ROUTES_PROBE_EVERY ) )
			continue;

		note asked;

		asked.kind = note_kind::PROBE;
		asked.salt = peer.salt;
		asked.number = of.hosting ? static_cast < uint16_t > ( i ) : of.number;
		stock::bytes_copy ( asked.pair, peer.pair, NOTES_SECRET_BYTES );
		peer.probed = now;
		rooms_put ( asked, straight ? peer.straight : peer.place, out );

	}

}

void net::routes_leave ( route& of, stock::list < relay_sent >& out ) {

	note made;

	made.kind = note_kind::LEAVE;

	if ( of.seated )
		routes_put ( of, made, out );

	of = route ( );

}