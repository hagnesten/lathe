#include "net/transport/endpoint/endpoint.h"
#include "stock/ciphers/curve25519/curve25519.h"
#include "stock/ciphers/sealing/sealing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

net::endpoint::~endpoint ( ) {

	wire_close ( wire );

}

bool net::endpoint_start ( endpoint& of, const link_settings& settings, stock::text& why ) {

	wire_close ( of.wire );
	of.settings = settings;
	of.sim = simulator ( );
	of.serving = false;
	of.links.clear ( );
	of.joining.clear ( );
	of.events.clear ( );
	of.counters = link_counters ( );
	of.room.resize ( SOCKETS_ROOM );

	of.random = stock::random_seeded ( settings.seed, settings.seed ^ 0x5EEDull );

	if ( !endpoint_draw ( of, of.secret, HANDSHAKE_SECRET_BYTES ) || !endpoint_draw ( of, of.identity, PACKETS_KEY_BYTES ) ) {

		why = stock::text ( ENDPOINT_NO_RANDOM );

		return false;

	}

	if ( handshake_key_given ( settings.identity ) )
		stock::bytes_copy ( of.identity, settings.identity, PACKETS_KEY_BYTES );

	stock::curve25519_public ( of.identity, of.open_key );

	return true;

}

bool net::endpoint_open_socket ( endpoint& of, const link_settings& settings, const os::net_address& at, stock::text& why ) {

	os::socket_error failed = os::socket_error::NONE;

	if ( !endpoint_start ( of, settings, why ) )
		return false;

	if ( wire_open_socket ( of.wire, at, failed ) )
		return true;

	why = stock::text ( os::socket_error_name ( failed ) );

	return false;

}

bool net::endpoint_open_hub ( endpoint& of, const link_settings& settings, wire_hub& hub, stock::text& why ) {

	if ( !endpoint_start ( of, settings, why ) )
		return false;

	if ( wire_open_hub ( of.wire, hub ) )
		return true;

	why = stock::text ( "the in-process network is full" );

	return false;

}

void net::endpoint_simulate ( endpoint& of, const sim_settings& settings ) {

	sim_start ( of.sim, settings );

}

void net::endpoint_serve ( endpoint& of ) {

	of.serving = true;
	of.links.clear ( );
	of.links.resize ( of.settings.links_most > 0 ? of.settings.links_most : 1 );

}

bool net::endpoint_offer ( endpoint& of, const os::net_address& relay, bool hidden, const stock::text& code, int64_t now, stock::text& why ) {

	uint64_t salt = 0;

	if ( !endpoint_draw ( of, &salt, sizeof ( salt ) ) ) {

		why = stock::text ( ENDPOINT_NO_RANDOM );

		return false;

	}

	routes_host ( of.wire.through, relay, hidden, code.get ( ), salt, now );

	return true;

}

bool net::endpoint_connect ( endpoint& of, const os::net_address& server, int64_t now, stock::text& why ) {

	uint64_t salt = 0;
	uint8_t secret [ PACKETS_KEY_BYTES ] = { };

	if ( !wire_is_open ( of.wire ) || server.family == os::address_family::NONE ) {

		why = stock::text ( "the server address cannot be used" );

		return false;

	}

	if ( !endpoint_draw ( of, &salt, sizeof ( salt ) ) || !endpoint_draw ( of, secret, PACKETS_KEY_BYTES ) ) {

		why = stock::text ( ENDPOINT_NO_RANDOM );

		return false;

	}

	bool coded = !of.settings.code.empty ( );

	if ( coded && !routes_join ( of.wire.through, server, of.settings.code.get ( ), salt, now ) ) {

		why = stock::writer ( ).add ( of.settings.code ).add ( " is not a join code, which has eight letters and digits" ).take ( );

		return false;

	}

	of.serving = false;
	of.links.clear ( );
	of.links.resize ( 1 );

	link& made = of.links [ 0 ];

	made.state = link_state::REQUESTING;
	made.peer = coded ? routes_address ( ROOMS_HOST ) : server;
	made.salt = salt;
	made.script.protocol = of.settings.protocol;
	made.script.version = of.settings.version;
	made.script.salt = salt;
	stock::bytes_copy ( made.secret, secret, PACKETS_KEY_BYTES );
	stock::curve25519_public ( secret, made.script.client );
	made.started = now;
	made.last_received = now;
	made.last_sent = now - of.settings.retry;

	return true;

}

int32_t net::endpoint_update ( endpoint& of, int64_t now ) {

	int32_t taken = 0;
	int32_t got = 0;
	os::net_address from;

	endpoint_return ( of, now );

	if ( of.sim.on )
		sim_flush ( of.sim, now, of.wire );

	wire_update ( of.wire, now );

	while ( taken < ENDPOINT_RECEIVES_MOST && wire_receive ( of.wire, of.room.data ( ), of.room.count ( ), got, from ) ) {

		endpoint_take ( of, of.room.data ( ), got, from, now );
		taken++;

	}

	for ( int32_t i = 0; i < ENDPOINT_ACCEPTS_MOST && !of.joining.empty ( ); i++ ) {

		endpoint_joining next = of.joining [ 0 ];

		of.joining.remove ( 0 );
		endpoint_accept ( of, next.said, next.from, now );

	}

	for ( int32_t i = 0; i < of.links.count ( ); i++ ) {

		link& one = of.links [ i ];

		if ( one.state == link_state::REQUESTING || one.state == link_state::RESPONDING ) {

			if ( of.wire.through.state == route_state::FAILED ) {

				endpoint_end ( of, i, endpoint_refusal ( of.wire.through.refusal ), now );

				continue;

			}

			if ( now - one.started > of.settings.connect_most ) {

				endpoint_end ( of, i, link_end::TIMED_OUT, now );

				continue;

			}

			if ( now - one.last_sent < of.settings.retry )
				continue;

			hello asked;

			asked.kind = one.state == link_state::REQUESTING ? packet_kind::REQUEST : packet_kind::RESPONSE;
			asked.protocol = of.settings.protocol;
			asked.version = of.settings.version;
			asked.salt = one.salt;
			stock::bytes_copy ( asked.token, one.token, PACKETS_TOKEN_BYTES );
			stock::bytes_copy ( asked.key, one.script.client, PACKETS_KEY_BYTES );
			endpoint_put_hello ( of, asked, one.peer, now );
			one.last_sent = now;

			continue;

		}

		if ( one.state != link_state::CONNECTED )
			continue;

		if ( now - one.last_received > of.settings.timeout ) {

			endpoint_end ( of, i, link_end::TIMED_OUT, now );

			continue;

		}

		link_resolve ( one, now, of.settings );
		endpoint_flush ( of, i, now );

	}

	if ( of.sim.on )
		sim_flush ( of.sim, now, of.wire );

	return taken;

}

void net::endpoint_return ( endpoint& of, int64_t now ) {

	int64_t away = now - of.updated - ENDPOINT_AWAY;

	of.updated = now;

	if ( away <= 0 )
		return;

	for ( link& one : of.links ) {

		one.started = stock::min ( one.started + away, now );
		one.last_received = stock::min ( one.last_received + away, now );

	}

}

void net::endpoint_take ( endpoint& of, const uint8_t* bytes, int32_t size, const os::net_address& from, int64_t now ) {

	of.counters.received_packets++;
	of.counters.received_bytes += size;

	if ( size < 1 + PACKETS_CHECK_BYTES || size > PACKETS_SIZE_MOST ) {

		of.counters.malformed++;

		return;

	}

	packet_kind kind = static_cast < packet_kind > ( bytes [ 0 ] );

	if ( packet_is_hello ( kind ) ) {

		endpoint_take_hello ( of, bytes, size, from, now );

		return;

	}

	if ( kind != packet_kind::PAYLOAD && kind != packet_kind::DISCONNECT ) {

		of.counters.malformed++;

		return;

	}

	int32_t index = endpoint_find ( of, from );

	if ( index < 0 || of.links [ index ].state != link_state::CONNECTED ) {

		of.counters.stale++;

		return;

	}

	link& one = of.links [ index ];
	int64_t malformed = one.counters.malformed;
	int64_t forged = one.counters.forged;

	link_read ( one, bytes, size, now, of.settings );
	of.counters.malformed += one.counters.malformed - malformed;
	of.counters.forged += one.counters.forged - forged;

	if ( one.state == link_state::CONNECTED && one.ack_pending && one.unacked >= ACKS_BITS / 2 ) {

		link_build ( one, now, false, of.scratch );
		endpoint_put ( of, one.peer, of.scratch.data ( ), of.scratch.count ( ), now );
		link_note_sent ( one, now, of.scratch.count ( ) );

	}

	if ( one.state == link_state::ENDED && one.ended == link_end::DISCONNECTED ) {

		one.state = link_state::CONNECTED;
		endpoint_end ( of, index, link_end::DISCONNECTED, now );

	}

}

void net::endpoint_take_hello ( endpoint& of, const uint8_t* bytes, int32_t size, const os::net_address& from, int64_t now ) {

	hello given;

	if ( !hello_read ( bytes, size, given ) ) {

		of.counters.malformed++;

		return;

	}

	if ( given.protocol != of.settings.protocol ) {

		of.counters.refused++;

		return;

	}

	hello answer;

	answer.protocol = of.settings.protocol;
	answer.version = of.settings.version;
	answer.salt = given.salt;

	if ( of.serving ) {

		if ( given.kind != packet_kind::REQUEST && given.kind != packet_kind::RESPONSE ) {

			of.counters.malformed++;

			return;

		}

		if ( given.version != of.settings.version ) {

			answer.kind = packet_kind::DENY;
			answer.reason = deny_reason::VERSION;
			endpoint_put_hello ( of, answer, from, now );

			return;

		}

		if ( given.kind == packet_kind::REQUEST ) {

			answer.kind = packet_kind::CHALLENGE;
			stock::bytes_copy ( answer.key, of.open_key, PACKETS_KEY_BYTES );
			handshake_token ( of.secret, from, given.salt, now / HANDSHAKE_WINDOW, answer.token );
			endpoint_put_hello ( of, answer, from, now );

			return;

		}

		endpoint_take_response ( of, given, from, now );

		return;

	}

	if ( of.links.empty ( ) || !os::address_same ( of.links [ 0 ].peer, from ) || of.links [ 0 ].salt != given.salt ) {

		of.counters.stale++;

		return;

	}

	link& mine = of.links [ 0 ];
	bool waiting = mine.state == link_state::REQUESTING || mine.state == link_state::RESPONDING;

	if ( given.kind == packet_kind::CHALLENGE && mine.state == link_state::REQUESTING ) {

		endpoint_take_challenge ( of, given, now );

		return;

	}

	if ( given.kind == packet_kind::ACCEPT && mine.state == link_state::RESPONDING ) {

		endpoint_take_accept ( of, given, now );

		return;

	}

	if ( given.kind == packet_kind::DENY && waiting ) {

		endpoint_end ( of, 0, given.reason == deny_reason::VERSION ? link_end::DENIED_VERSION : link_end::DENIED_FULL, now );

		return;

	}

	if ( given.kind == packet_kind::REQUEST || given.kind == packet_kind::RESPONSE )
		of.counters.malformed++;

}

void net::endpoint_take_response ( endpoint& of, const hello& given, const os::net_address& from, int64_t now ) {

	if ( !handshake_token_fine ( of.secret, from, given.salt, now, given.token ) ) {

		of.counters.refused++;

		return;

	}

	int32_t index = endpoint_find ( of, from );
	bool known = index >= 0 && of.links [ index ].state == link_state::CONNECTED;

	if ( known && of.links [ index ].salt == given.salt ) {

		endpoint_put ( of, from, of.links [ index ].accept.data ( ), of.links [ index ].accept.count ( ), now );

		return;

	}

	for ( const endpoint_joining& one : of.joining )
		if ( os::address_same ( one.from, from ) )
			return;

	if ( of.joining.count ( ) < of.links.count ( ) )
		of.joining.push ( { given, from } );

}

void net::endpoint_accept ( endpoint& of, const hello& given, const os::net_address& from, int64_t now ) {

	int32_t index = endpoint_find ( of, from );
	bool known = index >= 0 && of.links [ index ].state == link_state::CONNECTED;
	hello answer;

	answer.protocol = of.settings.protocol;
	answer.version = of.settings.version;
	answer.salt = given.salt;

	if ( !known && endpoint_free_slot ( of ) < 0 ) {

		answer.kind = packet_kind::DENY;
		answer.reason = deny_reason::FULL;
		endpoint_put_hello ( of, answer, from, now );

		return;

	}

	uint8_t fresh_secret [ PACKETS_KEY_BYTES ] = { };
	handshake_script script;
	handshake_keys keys;

	if ( !endpoint_draw ( of, fresh_secret, PACKETS_KEY_BYTES ) ) {

		of.counters.refused++;

		return;

	}

	script.protocol = of.settings.protocol;
	script.version = of.settings.version;
	script.salt = given.salt;
	stock::bytes_copy ( script.client, given.key, PACKETS_KEY_BYTES );
	stock::bytes_copy ( script.server, of.open_key, PACKETS_KEY_BYTES );
	stock::curve25519_public ( fresh_secret, script.fresh );

	bool agreed = handshake_server_keys ( script, of.identity, fresh_secret, keys );

	stock::bytes_zero ( fresh_secret, PACKETS_KEY_BYTES );

	if ( !agreed ) {

		of.counters.refused++;

		return;

	}

	if ( known )
		endpoint_end ( of, index, link_end::DISCONNECTED, now );

	int32_t slot = endpoint_free_slot ( of );
	link& made = of.links [ slot ];

	made = link ( );
	made.peer = from;
	made.salt = given.salt;
	made.script = script;
	made.keys = keys;
	made.slot = static_cast < uint16_t > ( slot );
	made.started = now;
	link_begin ( made, now, of.settings );
	made.last_sent = now - of.settings.keep_alive;

	link_event happened;

	happened.kind = link_event_kind::CONNECTED;
	happened.link = slot;
	of.events.push ( happened );
	answer.kind = packet_kind::ACCEPT;
	answer.slot = made.slot;
	stock::bytes_copy ( answer.key, script.fresh, PACKETS_KEY_BYTES );
	handshake_proof ( keys.sending, made.slot, answer.tag );
	hello_write ( answer, made.accept );
	endpoint_put ( of, from, made.accept.data ( ), made.accept.count ( ), now );

}

void net::endpoint_take_challenge ( endpoint& of, const hello& given, int64_t now ) {

	link& mine = of.links [ 0 ];

	if ( handshake_key_given ( of.settings.server_key ) && !stock::bytes_equal ( of.settings.server_key, given.key, PACKETS_KEY_BYTES ) ) {

		endpoint_end ( of, 0, link_end::WRONG_SERVER, now );

		return;

	}

	stock::bytes_copy ( mine.token, given.token, PACKETS_TOKEN_BYTES );
	stock::bytes_copy ( mine.script.server, given.key, PACKETS_KEY_BYTES );
	mine.state = link_state::RESPONDING;
	mine.last_sent = now - of.settings.retry;

}

void net::endpoint_take_accept ( endpoint& of, const hello& given, int64_t now ) {

	link& mine = of.links [ 0 ];
	uint8_t proof [ PACKETS_TAG_BYTES ] = { };

	stock::bytes_copy ( mine.script.fresh, given.key, PACKETS_KEY_BYTES );

	bool agreed = handshake_client_keys ( mine.script, mine.secret, mine.keys );

	handshake_proof ( mine.keys.receiving, given.slot, proof );

	if ( !agreed || !stock::sealing_same ( proof, given.tag, PACKETS_TAG_BYTES ) ) {

		of.counters.forged++;

		return;

	}

	stock::bytes_zero ( mine.secret, PACKETS_KEY_BYTES );
	mine.slot = given.slot;
	link_begin ( mine, now, of.settings );
	mine.last_sent = now - of.settings.keep_alive;

	link_event happened;

	happened.kind = link_event_kind::CONNECTED;
	happened.link = 0;
	of.events.push ( happened );

}

void net::endpoint_put ( endpoint& of, const os::net_address& to, const uint8_t* bytes, int32_t size, int64_t now ) {

	of.counters.sent_packets++;
	of.counters.sent_bytes += size;

	if ( of.sim.on )
		sim_send ( of.sim, now, to, bytes, size );
	else
		wire_send ( of.wire, to, bytes, size );

}

void net::endpoint_put_hello ( endpoint& of, const hello& made, const os::net_address& to, int64_t now ) {

	hello_write ( made, of.scratch );
	endpoint_put ( of, to, of.scratch.data ( ), of.scratch.count ( ), now );

}

void net::endpoint_flush ( endpoint& of, int32_t index, int64_t now ) {

	link& one = of.links [ index ];

	pace_refill ( one.pace, now );

	for ( int32_t round = 0; round < LINKS_PACKETS_MOST; round++ ) {

		bool has = link_has_messages ( one, now );
		bool must = one.ack_pending || now - one.last_sent >= of.settings.keep_alive;

		if ( !has && !must )
			break;

		bool allowed = one.pace.tokens > 0.0;

		if ( has && !allowed ) {

			one.pace.limited = true;

			if ( !must )
				break;

		}

		link_build ( one, now, has && allowed, of.scratch );
		endpoint_put ( of, one.peer, of.scratch.data ( ), of.scratch.count ( ), now );
		link_note_sent ( one, now, of.scratch.count ( ) );

		if ( !( has && allowed ) )
			break;

		if ( round + 1 == LINKS_PACKETS_MOST && link_has_messages ( one, now ) )
			one.pace.limited = true;

	}

	if ( one.unreliable_read < one.unreliable_out.count ( ) )
		one.pace.limited = true;

	link_drop_unsent ( one );

}

void net::endpoint_end ( endpoint& of, int32_t index, link_end why, int64_t now ) {

	if ( index < 0 || index >= of.links.count ( ) )
		return;

	link& one = of.links [ index ];
	bool was_connected = one.state == link_state::CONNECTED;

	if ( one.state == link_state::FREE || one.state == link_state::ENDED )
		return;

	if ( was_connected && why == link_end::CLOSED ) {

		link_build_end ( one, of.scratch );

		for ( int32_t i = 0; i < ENDPOINT_GOODBYES; i++ )
			endpoint_put ( of, one.peer, of.scratch.data ( ), of.scratch.count ( ), now );

	}

	one.ended = why;
	one.state = of.serving ? link_state::FREE : link_state::ENDED;
	one.inbox.clear ( );
	one.inbox_read = 0;
	one.unreliable_out.clear ( );
	one.unreliable_read = 0;

	link_event happened;

	happened.kind = link_event_kind::ENDED;
	happened.link = index;
	happened.why = why;
	of.events.push ( happened );

}

int32_t net::endpoint_find ( const endpoint& of, const os::net_address& peer ) {

	for ( int32_t i = 0; i < of.links.count ( ); i++ )
		if ( of.links [ i ].state != link_state::FREE && os::address_same ( of.links [ i ].peer, peer ) )
			return i;

	return ENDPOINT_NONE;

}

int32_t net::endpoint_free_slot ( endpoint& of ) {

	for ( int32_t i = 0; i < of.links.count ( ); i++ )
		if ( of.links [ i ].state == link_state::FREE )
			return i;

	return ENDPOINT_NONE;

}

bool net::endpoint_send ( endpoint& of, int32_t index, channel on, const void* bytes, int32_t size ) {

	if ( index < 0 || index >= of.links.count ( ) )
		return false;

	return link_send ( of.links [ index ], on, static_cast < const uint8_t* > ( bytes ), size, of.settings );

}

bool net::endpoint_receive ( endpoint& of, int32_t index, delivered& out ) {

	if ( index < 0 || index >= of.links.count ( ) )
		return false;

	return link_receive ( of.links [ index ], out );

}

bool net::endpoint_connected ( const endpoint& of, int32_t index ) {

	return index >= 0 && index < of.links.count ( ) && of.links [ index ].state == link_state::CONNECTED;

}

int32_t net::endpoint_count ( const endpoint& of ) {

	int32_t count = 0;

	for ( const link& one : of.links )
		count += one.state == link_state::CONNECTED ? 1 : 0;

	return count;

}

void net::endpoint_disconnect ( endpoint& of, int32_t index, int64_t now ) {

	endpoint_end ( of, index, link_end::CLOSED, now );

}

void net::endpoint_close ( endpoint& of, int64_t now ) {

	for ( int32_t i = 0; i < of.links.count ( ); i++ )
		if ( of.links [ i ].state == link_state::CONNECTED )
			endpoint_end ( of, i, link_end::CLOSED, now );

	if ( of.sim.on )
		sim_flush ( of.sim, 0x7FFFFFFFFFFFFFFFll, of.wire );

	wire_close ( of.wire );

}

net::link_end net::endpoint_refusal ( note_refusal why ) {

	switch ( why ) {

		case note_refusal::NO_SUCH_CODE:
		case note_refusal::TOO_MANY_TRIES:
			return link_end::WRONG_CODE;

		case note_refusal::ROOM_FULL:
			return link_end::DENIED_FULL;

		case note_refusal::VERSION:
			return link_end::DENIED_VERSION;

		default:
			return link_end::TIMED_OUT;

	}

}

bool net::endpoint_draw ( endpoint& of, void* into, int32_t size ) {

	if ( of.settings.seed == 0 )
		return of.settings.entropy ( into, size );

	uint8_t* at = static_cast < uint8_t* > ( into );

	for ( int32_t i = 0; i < size; i += 4 ) {

		uint32_t word = stock::random_next ( of.random );

		stock::bytes_copy ( at + i, &word, stock::min ( size - i, 4 ) );

	}

	return true;

}

void net::endpoint_rate ( endpoint& of, int32_t index, int32_t most ) {

	of.links [ index ].rate_most = most;

}

const net::link* net::endpoint_link ( const endpoint& of, int32_t index ) {

	return index >= 0 && index < of.links.count ( ) ? &of.links [ index ] : nullptr;

}

os::net_address net::endpoint_address ( const endpoint& of ) {

	return of.wire.address;

}