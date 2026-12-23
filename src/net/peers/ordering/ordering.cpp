#include "net/peers/ordering/ordering.h"
#include "net/peers/worlds/worlds.h"
#include "net/replication/messages/messages.h"
#include "net/sessions/server_side/server_side.h"
#include "net/sessions/ticking/ticking.h"
#include "stock/math/scalar/scalar.h"

void net::ordering_start ( peer_order& of, int32_t places ) {

	of = peer_order ( );
	of.kept.resize ( FRAMES_KEPT );
	of.places.resize ( places );

}

bool net::ordering_tick ( server_side& of, int64_t now ) {

	peer_frame& made = of.order.kept [ static_cast < int32_t > ( of.tick % FRAMES_KEPT ) ];
	network_facts facts;

	ordering_frame ( of, made );
	facts.role = TYPES_NET_SERVER;
	facts.server_tick = of.tick;
	facts.clients = frames_count ( made.present );
	ticking_network ( *of.in, facts );
	frames_apply ( made, of.replicas.catalog, *of.in );

	stock::list < peer_command > asked;

	if ( !ticking_run ( *of.in, *of.plan, of.jobs, of.tick, &of.replicas.catalog, &asked ) ) {

		of.problem = of.plan->problem;

		return false;

	}

	int64_t second = stock::max ( stock::round_to_int64 ( 1.0 / of.step ), 1ll );

	if ( of.tick % second == 0 )
		of.order.proofs [ of.tick / second % ORDERING_PROOFS ] = { of.tick, frames_hash ( *of.in ) };

	ordering_give ( of, now );

	for ( int32_t slot = 0; slot < of.seats.count ( ); slot++ )
		if ( of.order.places [ slot ].given && endpoint_connected ( of.link, of.seats [ slot ].link ) )
			ordering_send ( of, slot );

	endpoint_update ( of.link, now );

	return true;

}

void net::ordering_frame ( server_side& of, peer_frame& out ) {

	int64_t length = static_cast < int64_t > ( of.step * 1.0e9 );

	out = stock::move ( of.order.next );
	of.order.next = peer_frame ( );
	out.tick = of.tick;

	for ( int32_t slot = 0; slot < of.seats.count ( ) && !server_side_watching ( of, slot ); slot++ ) {

		seat& one = of.seats [ slot ];
		stock::list < peer_command >& waiting = of.order.places [ slot ].waiting;

		if ( one.state == seat_state::FREE )
			continue;

		const input_command* given = one.state == seat_state::TAKEN ? inputs_at ( one.inputs, of.tick ) : nullptr;

		if ( given ) {

			one.last = *given;
			one.applied = of.tick;

		} else {

			one.missing++;
			frames_repeat ( one.last.given );

		}

		if ( carrying_give ( one.carried, of.settings.moments.on, given ? given->tick - given->jumped : -1, one.last.given ) || given )
			input::pressing_refuse ( of.settings.moments.presses, one.watch, of.tick * length, length, one.last.given );

		out.present |= 1u << slot;
		out.given [ slot ] = one.last.given;

		while ( !waiting.empty ( ) && out.commands.count ( ) < FRAMES_COMMANDS_MOST ) {

			out.commands.push ( stock::move ( waiting [ 0 ] ) );
			waiting.remove ( 0 );

		}

	}

}

void net::ordering_hear ( server_side& of, int32_t slot, stock::pack_reader& in, uint8_t kind, int64_t now ) {

	peer_place& place = of.order.places [ slot ];

	in.u8 ( );

	if ( kind == MESSAGES_PEER_COMMAND ) {

		peer_command made;

		if ( server_side_watching ( of, slot ) || !frames_command_read ( in, of.replicas.catalog, made ) )
			return;

		const stock::text& needs = of.replicas.catalog.events [ made.event ].needs;

		if ( place.waiting.count ( ) == ORDERING_COMMANDS_WAITING || ( !needs.empty ( ) && !rights_has ( of.seats [ slot ].rights, needs.get ( ) ) ) ) {

			of.order.dropped++;

			return;

		}

		made.sender = slot;
		place.waiting.push ( stock::move ( made ) );

	}

	if ( kind != MESSAGES_PEER_PROOF )
		return;

	int64_t tick = static_cast < int64_t > ( in.varint ( ) );
	uint64_t hash = in.u64 ( );

	for ( const peer_proof& one : of.order.proofs ) {

		if ( in.failed || one.tick < 0 || one.tick != tick || one.hash == hash || now - place.given_at < ORDERING_WORLD_AGAIN )
			continue;

		of.order.differing++;
		place.given = false;

	}

}

void net::ordering_give ( server_side& of, int64_t now ) {

	stock::pack_writer message;

	for ( int32_t slot = 0; slot < of.seats.count ( ); slot++ ) {

		seat& one = of.seats [ slot ];
		peer_place& place = of.order.places [ slot ];

		if ( one.state != seat_state::TAKEN || place.given || one.removed )
			continue;

		if ( message.bytes.empty ( ) ) {

			peer_world made;

			made.last = of.order.kept [ static_cast < int32_t > ( of.tick % FRAMES_KEPT ) ];
			worlds_copy ( *of.in, made );

			if ( !worlds_write ( made, message ) )
				return;

		}

		place.given = endpoint_send ( of.link, one.link, channel::RELIABLE, message.bytes.data ( ), message.bytes.count ( ) );
		place.given_at = now;
		place.acked = place.acked < 0 ? of.tick : place.acked;

		if ( place.given )
			continue;

		of.problem = stock::text ( ORDERING_TOO_LARGE );
		one.removed = true;

	}

}

void net::ordering_send ( server_side& of, int32_t slot ) {

	peer_place& place = of.order.places [ slot ];
	peer_news news;

	if ( of.tick - place.acked >= FRAMES_KEPT ) {

		place.given = false;
		place.acked = of.tick;

		return;

	}

	news.tick = of.tick;
	news.heard = stock::max ( of.seats [ slot ].newest, 0ll );

	for ( int64_t tick = place.acked + 1; tick <= of.tick && news.frames.count ( ) < FRAMES_SENT_MOST; tick++ )
		news.frames.push ( of.order.kept [ static_cast < int32_t > ( tick % FRAMES_KEPT ) ] );

	for ( int32_t other = 0; other < of.seats.count ( ) && !server_side_watching ( of, other ); other++ ) {

		if ( other == slot || of.seats [ other ].state != seat_state::TAKEN )
			continue;

		for ( int64_t tick = of.tick + 1; tick <= of.tick + FRAMES_EARLY_MOST; tick++ ) {

			const input_command* given = inputs_at ( of.seats [ other ].inputs, tick );

			if ( !given )
				break;

			news.early [ other ].push ( given->given );

		}

	}

	int32_t count = news.frames.count ( );

	do {

		of.scratch.clear ( );
		frames_news_write ( news, count, of.scratch );
		count /= 2;

	} while ( of.scratch.bytes.count ( ) > ORDERING_FRAMES_BYTES && count > 0 );

	of.snapshots++;
	of.snapshot_bytes += of.scratch.bytes.count ( );
	endpoint_send ( of.link, of.seats [ slot ].link, channel::UNRELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );

}