#include "net/transport/endpoint/endpoint.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"

net::endpoint::~endpoint ( ) {

	wire_close ( wire );

}

bool net::endpoint_start ( endpoint& of, const link_settings& settings, stock::text& why ) {

	wire_close ( of.wire );
	of.settings = settings;
	of.sim = simulator ( );
	of.serving = false;
	of.links.clear ( );
	of.events.clear ( );
	of.counters = link_counters ( );
	of.room.resize ( SOCKETS_ROOM );

	of.random = stock::random_seeded ( settings.seed, settings.seed ^ 0x5EEDull );

	if ( endpoint_draw ( of, of.secret, HANDSHAKE_SECRET_BYTES ) )
		return true;

	why = stock::text ( ENDPOINT_NO_RANDOM );

	return false;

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

bool net::endpoint_connect ( endpoint& of, const os::net_address& server, int64_t now, stock::text& why ) {

	uint64_t salt = 0;

	if ( !wire_is_open ( of.wire ) || server.family == os::address_family::NONE ) {

		why = stock::text ( "the server address cannot be used" );

		return false;

	}

	if ( !endpoint_draw ( of, &salt, sizeof ( salt ) ) ) {

		why = stock::text ( ENDPOINT_NO_RANDOM );

		return false;

	}

	of.serving = false;
	of.links.clear ( );
	of.links.resize ( 1 );

	link& made = of.links [ 0 ];

	made.state = link_state::REQUESTING;
	made.peer = server;
	made.salt = salt;
	made.started = now;
	made.last_received = now;
	made.last_sent = now - of.settings.retry;

	return true;

}

int32_t net::endpoint_update ( endpoint& of, int64_t now ) {

	int32_t taken = 0;
	int32_t got = 0;
	os::net_address from;

	if ( of.sim.on )
		sim_flush ( of.sim, now, of.wire );

	while ( taken < ENDPOINT_RECEIVES_MOST && wire_receive ( of.wire, of.room.data ( ), of.room.count ( ), got, from ) ) {

		endpoint_take ( of, of.room.data ( ), got, from, now );
		taken++;

	}

	for ( int32_t i = 0; i < of.links.count ( ); i++ ) {

		link& one = of.links [ i ];

		if ( one.state == link_state::REQUESTING || one.state == link_state::RESPONDING ) {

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

		int32_t index = endpoint_find ( of, from );

		if ( given.kind == packet_kind::REQUEST ) {

			if ( index >= 0 && of.links [ index ].state == link_state::CONNECTED && of.links [ index ].salt == given.salt ) {

				answer.kind = packet_kind::ACCEPT;
				answer.key = of.links [ index ].key;
				answer.slot = of.links [ index ].slot;
				endpoint_put_hello ( of, answer, from, now );

				return;

			}

			answer.kind = packet_kind::CHALLENGE;
			handshake_token ( of.secret, from, given.salt, now / HANDSHAKE_WINDOW, answer.token );
			endpoint_put_hello ( of, answer, from, now );

			return;

		}

		if ( !handshake_token_fine ( of.secret, from, given.salt, now, given.token ) ) {

			of.counters.refused++;

			return;

		}

		if ( index >= 0 && of.links [ index ].state == link_state::CONNECTED ) {

			if ( of.links [ index ].salt == given.salt ) {

				answer.kind = packet_kind::ACCEPT;
				answer.key = of.links [ index ].key;
				answer.slot = of.links [ index ].slot;
				endpoint_put_hello ( of, answer, from, now );

				return;

			}

			endpoint_end ( of, index, link_end::DISCONNECTED, now );

		}

		int32_t slot = endpoint_free_slot ( of );

		if ( slot < 0 ) {

			answer.kind = packet_kind::DENY;
			answer.reason = deny_reason::FULL;
			endpoint_put_hello ( of, answer, from, now );

			return;

		}

		uint64_t key = 0;

		if ( !endpoint_draw ( of, &key, sizeof ( key ) ) ) {

			of.counters.refused++;

			return;

		}

		link& made = of.links [ slot ];

		made = link ( );
		made.peer = from;
		made.salt = given.salt;
		made.key = key;
		made.slot = static_cast < uint16_t > ( slot );
		made.started = now;
		link_begin ( made, now, of.settings );
		made.last_sent = now - of.settings.keep_alive;

		link_event happened;

		happened.kind = link_event_kind::CONNECTED;
		happened.link = slot;
		of.events.push ( happened );
		answer.kind = packet_kind::ACCEPT;
		answer.key = made.key;
		answer.slot = made.slot;
		endpoint_put_hello ( of, answer, from, now );

		return;

	}

	if ( of.links.empty ( ) || !os::address_same ( of.links [ 0 ].peer, from ) || of.links [ 0 ].salt != given.salt ) {

		of.counters.stale++;

		return;

	}

	link& mine = of.links [ 0 ];
	bool waiting = mine.state == link_state::REQUESTING || mine.state == link_state::RESPONDING;

	if ( given.kind == packet_kind::CHALLENGE && mine.state == link_state::REQUESTING ) {

		stock::bytes_copy ( mine.token, given.token, PACKETS_TOKEN_BYTES );
		mine.state = link_state::RESPONDING;
		answer.kind = packet_kind::RESPONSE;
		answer.version = of.settings.version;
		stock::bytes_copy ( answer.token, mine.token, PACKETS_TOKEN_BYTES );
		endpoint_put_hello ( of, answer, from, now );
		mine.last_sent = now;

		return;

	}

	if ( given.kind == packet_kind::ACCEPT && waiting ) {

		mine.key = given.key;
		mine.slot = given.slot;
		link_begin ( mine, now, of.settings );
		mine.last_sent = now - of.settings.keep_alive;

		link_event happened;

		happened.kind = link_event_kind::CONNECTED;
		happened.link = 0;
		of.events.push ( happened );

		return;

	}

	if ( given.kind == packet_kind::DENY && waiting ) {

		endpoint_end ( of, 0, given.reason == deny_reason::VERSION ? link_end::DENIED_VERSION : link_end::DENIED_FULL, now );

		return;

	}

	if ( given.kind == packet_kind::REQUEST || given.kind == packet_kind::RESPONSE )
		of.counters.malformed++;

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

const net::link* net::endpoint_link ( const endpoint& of, int32_t index ) {

	return index >= 0 && index < of.links.count ( ) ? &of.links [ index ] : nullptr;

}

os::net_address net::endpoint_address ( const endpoint& of ) {

	return of.wire.address;

}