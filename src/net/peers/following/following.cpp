#include "net/peers/following/following.h"
#include "net/replication/messages/messages.h"
#include "net/sessions/client_side/client_side.h"
#include "net/sessions/ticking/ticking.h"
#include "world/events/events.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void net::following_start ( peer_follow& of, int32_t delay, int32_t guesses ) {

	world::smoothing* drawn = of.drawn;

	of = peer_follow ( );
	of.on = true;
	of.drawn = drawn;
	of.delay = delay;
	of.guesses = guesses;
	of.sure.resize ( FRAMES_KEPT );
	of.used.resize ( guesses + 2 );
	of.states.resize ( guesses + 2 );

	for ( stock::list < peer_early >& one : of.early )
		one.resize ( FRAMES_KEPT );

}

void net::following_news ( client_side& of, stock::pack_reader& in ) {

	peer_follow& peers = of.peers;
	peer_news news;

	if ( !peers.loaded || !frames_news_read ( in, of.replicas.catalog, news ) )
		return;

	if ( !news.frames.empty ( ) && news.frames [ 0 ].tick > peers.known + 1 && peers.offered.last.tick > peers.known )
		following_load ( of );

	for ( peer_frame& one : news.frames ) {

		if ( one.tick != peers.known + 1 || one.tick >= peers.checked + FRAMES_KEPT )
			continue;

		peers.sure [ static_cast < int32_t > ( one.tick % FRAMES_KEPT ) ] = stock::move ( one );
		peers.known++;

	}

	for ( int32_t slot = 0; slot < FRAMES_PLAYERS_MOST; slot++ ) {

		int64_t tick = news.tick;

		for ( const lathe::input& one : news.early [ slot ] ) {

			tick++;
			peers.early [ slot ] [ static_cast < int32_t > ( tick % FRAMES_KEPT ) ] = { tick, one };

		}

	}

	if ( news.tick > of.snapshot_tick )
		client_side_steer ( of, news.tick, news.heard );

}

void net::following_world ( client_side& of, stock::pack_reader& in ) {

	peer_world made;

	if ( !worlds_read ( in, of.replicas.catalog, made ) )
		return;

	of.peers.offered = stock::move ( made );

	if ( !of.peers.loaded )
		following_load ( of );

}

void net::following_load ( client_side& of ) {

	peer_follow& peers = of.peers;
	peer_world given = stock::move ( peers.offered );
	int64_t tick = given.last.tick;
	int32_t at = static_cast < int32_t > ( tick % peers.states.count ( ) );
	stock::text why;

	peers.offered = peer_world ( );

	if ( peers.loaded ) {

		peer_world mine;

		peers.reloads++;
		peers.differs = stock::text ( FOLLOWING_PASSED );

		if ( peers.states [ at ].tick == tick && world::snapshot_restore ( *of.in, peers.states [ at ].kept ) ) {

			worlds_copy ( *of.in, mine );
			peers.differs = worlds_differ ( *of.in, mine, given );

		}

	}

	if ( !worlds_load ( given, *of.in, why ) ) {

		of.problem = why;
		of.ended = link_end::DISCONNECTED;
		peers.loaded = false;

		return;

	}

	peers.loaded = true;
	peers.checked = tick;
	peers.ran = tick;
	peers.known = stock::max ( peers.known, tick );
	peers.proof = peer_proof ( );
	peers.states [ at ].tick = tick;
	world::snapshot_take ( *of.in, peers.states [ at ].kept );
	peers.used [ at ] = stock::move ( given.last );

}

int64_t net::following_check ( peer_follow& of ) {

	for ( ; of.checked < stock::min ( of.known, of.ran ); of.checked++ ) {

		int64_t tick = of.checked + 1;

		if ( !frames_same ( of.sure [ static_cast < int32_t > ( tick % FRAMES_KEPT ) ], of.used [ static_cast < int32_t > ( tick % of.used.count ( ) ) ] ) )
			return tick;

	}

	return of.ran + 1;

}

bool net::following_run ( client_side& of ) {

	peer_follow& peers = of.peers;

	if ( !peers.loaded )
		return true;

	int64_t first = following_check ( peers );

	if ( peers.offered.last.tick >= 0 && peers.checked >= peers.offered.last.tick ) {

		following_load ( of );
		first = peers.ran + 1;

	}

	int64_t before = peers.ran;
	int64_t most = peers.known + peers.guesses;
	int64_t target = stock::max ( of.tick - peers.delay, before );

	if ( target > most ) {

		peers.waits++;
		target = most;

	}

	target = stock::min ( target, before + FOLLOWING_AT_ONCE );

	if ( !peers.loaded || target < first )
		return peers.loaded;

	peer_state& from = peers.states [ static_cast < int32_t > ( ( first - 1 ) % peers.states.count ( ) ) ];

	if ( first <= before ) {

		if ( !world::snapshot_restore ( *of.in, from.kept ) ) {

			of.problem = stock::text ( "the game could not be put back to an earlier tick" );

			return false;

		}

		of.corrections++;
		peers.rerun_ticks += before - first + 1;

	} else {

		for ( int32_t i = 0; i < of.in->events.count ( ); i++ ) {

			world::event_queue& queue = of.in->events [ i ];
			bool known = i < from.kept.events.count ( );

			queue.now = known ? from.kept.events [ i ].now : stock::list < uint8_t > ( );
			queue.next = known ? from.kept.events [ i ].next : stock::list < uint8_t > ( );

		}

	}

	int64_t second = stock::max ( stock::round_to_int64 ( 1.0 / of.step ), 1ll );
	const link* server = endpoint_link ( of.link, 0 );

	for ( int64_t tick = first; tick <= target; tick++ ) {

		int32_t at = static_cast < int32_t > ( tick % peers.used.count ( ) );
		peer_frame made;
		network_facts facts;

		following_frame ( of, tick, made );

		if ( tick == target && peers.drawn )
			world::smoothing_capture ( *peers.drawn, *of.in );

		facts.slot = of.watching ? -1 : of.slot;
		facts.watching = of.watching;
		facts.role = TYPES_NET_SERVER;
		facts.server_tick = peers.known;
		facts.rtt = server ? static_cast < float > ( static_cast < double > ( rtt_value ( server->rtt ) ) / 1.0e9 ) : 0.0f;
		facts.clients = frames_count ( made.present );
		facts.corrections = static_cast < uint32_t > ( of.corrections );
		ticking_network ( *of.in, facts );
		frames_apply ( made, of.replicas.catalog, *of.in );
		peers.used [ at ] = stock::move ( made );

		if ( of.rerunning )
			*of.rerunning = tick <= before;

		peers.running = true;

		bool fine = ticking_run ( *of.in, *of.plan, of.jobs, tick, &of.replicas.catalog );

		peers.running = false;

		if ( of.rerunning )
			*of.rerunning = false;

		if ( !fine ) {

			of.problem = of.plan->problem;

			return false;

		}

		if ( tick % second == 0 )
			peers.proof = { tick, frames_hash ( *of.in ) };

		peers.states [ at ].tick = tick;
		world::snapshot_take ( *of.in, peers.states [ at ].kept );
		peers.ran = tick;
		peers.checked = tick <= peers.known ? tick : peers.checked;

	}

	following_prove ( of );

	return true;

}

void net::following_frame ( const client_side& of, int64_t tick, peer_frame& out ) {

	const peer_follow& peers = of.peers;

	if ( tick <= peers.known ) {

		out = peers.sure [ static_cast < int32_t > ( tick % FRAMES_KEPT ) ];

		return;

	}

	const peer_frame& before = peers.used [ static_cast < int32_t > ( ( tick - 1 ) % peers.used.count ( ) ) ];
	const input_command* own = inputs_at ( of.commands, tick );

	out.tick = tick;
	out.present = before.present;

	for ( int32_t slot = 0; slot < FRAMES_PLAYERS_MOST; slot++ ) {

		const peer_early& known = peers.early [ slot ] [ static_cast < int32_t > ( tick % FRAMES_KEPT ) ];

		if ( ( out.present >> slot & 1 ) == 0 )
			continue;

		if ( slot == of.slot && own ) {

			out.given [ slot ] = own->given;

		} else if ( known.tick == tick ) {

			out.given [ slot ] = known.given;

		} else {

			out.given [ slot ] = before.given [ slot ];
			frames_repeat ( out.given [ slot ] );

		}

	}

}

void net::following_prove ( client_side& of ) {

	peer_proof& proof = of.peers.proof;

	if ( proof.tick < 0 || proof.tick > of.peers.checked )
		return;

	of.scratch.clear ( );
	of.scratch.u8 ( MESSAGES_PEER_PROOF );
	of.scratch.varint ( static_cast < uint64_t > ( proof.tick ) );
	of.scratch.u64 ( proof.hash );
	of.scratch.finish ( );
	endpoint_send ( of.link, 0, channel::RELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );
	proof.tick = -1;

}

void net::following_collect ( client_side& of ) {

	const net_catalog& catalog = of.replicas.catalog;

	for ( int32_t e = 0; e < catalog.events.count ( ); e++ ) {

		const net_event& kind = catalog.events [ e ];
		world::event_queue* queue = kind.flow == TYPES_FLOW_TO_SERVER ? world::events_queue ( *of.in, kind.type ) : nullptr;

		if ( !queue )
			continue;

		stock::list < uint8_t >* made_in [ 2 ] = { &queue->now, &queue->next };

		for ( stock::list < uint8_t >* posted : made_in ) {

			for ( int32_t at = 0; at + kind.size <= posted->count ( ) && !of.watching && of.peers.asked.count ( ) < ORDERING_COMMANDS_WAITING; at += kind.size ) {

				peer_command made;

				made.event = e;
				made.bytes.add ( posted->data ( ) + at, kind.size );
				of.peers.asked.push ( stock::move ( made ) );

			}

			posted->clear ( );

		}

	}

}

void net::following_send ( client_side& of ) {

	for ( const peer_command& one : of.peers.asked ) {

		of.scratch.clear ( );
		of.scratch.u8 ( MESSAGES_PEER_COMMAND );
		frames_command_write ( one, of.scratch );
		of.scratch.finish ( );
		endpoint_send ( of.link, 0, channel::RELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );

	}

	of.peers.asked.clear ( );

}