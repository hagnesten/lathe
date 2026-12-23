#include "net/peers/frames/frames.h"
#include "net/prediction/inputs/inputs.h"
#include "net/replication/messages/messages.h"
#include "net/sessions/ticking/ticking.h"
#include "input/moments/moments.h"
#include "world/events/events.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "world/snapshots/snapshots.h"
#include "stock/memory/bytes/bytes.h"

void net::frames_tell ( peer_frame& into, int32_t slot, seat_news what ) {

	uint32_t bit = 1u << slot;

	switch ( what ) {

		case seat_news::JOINED:

			into.joined |= bit;

			break;

		case seat_news::LEFT:

			if ( ( into.joined & bit ) == 0 )
				into.left |= bit;

			into.joined &= ~bit;
			into.away &= ~bit;
			into.back &= ~bit;

			break;

		case seat_news::LOST:

			into.away |= bit;

			break;

		case seat_news::BACK:

			if ( ( into.away & bit ) == 0 )
				into.back |= bit;

			into.away &= ~bit;

			break;

	}

}

bool net::frames_same ( const peer_frame& a, const peer_frame& b ) {

	if ( a.present != b.present || a.left != b.left || a.joined != b.joined || a.away != b.away || a.back != b.back || a.commands.count ( ) != b.commands.count ( ) )
		return false;

	for ( int32_t slot = 0; slot < FRAMES_PLAYERS_MOST; slot++ )
		if ( ( a.present >> slot & 1 ) != 0 && !frames_input_same ( a.given [ slot ], b.given [ slot ] ) )
			return false;

	for ( int32_t i = 0; i < a.commands.count ( ); i++ ) {

		const peer_command& x = a.commands [ i ];
		const peer_command& y = b.commands [ i ];

		if ( x.event != y.event || x.sender != y.sender || x.bytes.count ( ) != y.bytes.count ( ) || !stock::bytes_equal ( x.bytes.data ( ), y.bytes.data ( ), x.bytes.count ( ) ) )
			return false;

	}

	return true;

}

bool net::frames_input_same ( const lathe::input& a, const lathe::input& b ) {

	return stock::bytes_equal ( &a, &b, sizeof ( lathe::input ) );

}

void net::frames_repeat ( lathe::input& of ) {

	lathe::input next;

	next.buttons = of.buttons;
	next.move = of.move;
	next.aim = of.aim;
	input::moments_plain ( next );
	of = next;

}

int32_t net::frames_count ( uint32_t slots ) {

	int32_t count = 0;

	for ( ; slots != 0; slots &= slots - 1 )
		count++;

	return count;

}

void net::frames_command_write ( const peer_command& one, stock::pack_writer& out ) {

	out.varint ( static_cast < uint64_t > ( one.event ) );
	out.raw ( one.bytes.data ( ), one.bytes.count ( ) );

}

bool net::frames_command_read ( stock::pack_reader& in, const net_catalog& catalog, peer_command& out ) {

	uint64_t event = in.varint ( );

	if ( in.failed || event >= static_cast < uint64_t > ( catalog.events.count ( ) ) || catalog.events [ static_cast < int32_t > ( event ) ].flow != TYPES_FLOW_TO_SERVER )
		return false;

	out.event = static_cast < int32_t > ( event );
	out.bytes.resize ( catalog.events [ out.event ].size );

	return in.raw ( out.bytes.data ( ), out.bytes.count ( ) );

}

void net::frames_put ( const peer_frame& one, const peer_frame* before, stock::pack_writer& out ) {

	bool steady = before && one.present == before->present && ( one.left | one.joined | one.away | one.back ) == 0;

	out.flag ( steady );

	if ( !steady ) {

		out.bits ( one.present, FRAMES_PLAYERS_MOST );
		out.bits ( one.left, FRAMES_PLAYERS_MOST );
		out.bits ( one.joined, FRAMES_PLAYERS_MOST );
		out.bits ( one.away, FRAMES_PLAYERS_MOST );
		out.bits ( one.back, FRAMES_PLAYERS_MOST );

	}

	for ( int32_t slot = 0; slot < FRAMES_PLAYERS_MOST; slot++ )
		if ( ( one.present >> slot & 1 ) != 0 )
			inputs_pack ( out, one.given [ slot ], before && ( before->present >> slot & 1 ) != 0 ? &before->given [ slot ] : nullptr );

	out.flag ( !one.commands.empty ( ) );

	if ( one.commands.empty ( ) )
		return;

	out.varint ( static_cast < uint64_t > ( one.commands.count ( ) ) );

	for ( const peer_command& command : one.commands ) {

		out.varint ( static_cast < uint64_t > ( command.sender ) );
		frames_command_write ( command, out );

	}

}

bool net::frames_take ( stock::pack_reader& in, const net_catalog& catalog, const peer_frame* before, peer_frame& out ) {

	if ( in.flag ( ) ) {

		if ( !before )
			return false;

		out.present = before->present;

	} else {

		out.present = in.bits ( FRAMES_PLAYERS_MOST );
		out.left = in.bits ( FRAMES_PLAYERS_MOST );
		out.joined = in.bits ( FRAMES_PLAYERS_MOST );
		out.away = in.bits ( FRAMES_PLAYERS_MOST );
		out.back = in.bits ( FRAMES_PLAYERS_MOST );

	}

	for ( int32_t slot = 0; slot < FRAMES_PLAYERS_MOST; slot++ )
		if ( ( out.present >> slot & 1 ) != 0 && !inputs_unpack ( in, before && ( before->present >> slot & 1 ) != 0 ? &before->given [ slot ] : nullptr, out.given [ slot ] ) )
			return false;

	uint64_t count = in.flag ( ) ? in.varint ( ) : 0;

	if ( in.failed || count > FRAMES_COMMANDS_MOST )
		return false;

	for ( uint64_t i = 0; i < count; i++ ) {

		peer_command made;
		uint64_t sender = in.varint ( );

		if ( sender >= FRAMES_PLAYERS_MOST || !frames_command_read ( in, catalog, made ) )
			return false;

		made.sender = static_cast < int32_t > ( sender );
		out.commands.push ( stock::move ( made ) );

	}

	return !in.failed;

}

void net::frames_news_write ( const peer_news& news, int32_t count, stock::pack_writer& out ) {

	uint32_t slots = 0;

	out.u8 ( MESSAGES_PEER_FRAMES );
	out.varint ( static_cast < uint64_t > ( news.tick ) );
	out.varint ( static_cast < uint64_t > ( news.heard ) );
	out.varint ( static_cast < uint64_t > ( count ) );

	if ( count > 0 )
		out.varint ( static_cast < uint64_t > ( news.frames [ 0 ].tick ) );

	for ( int32_t i = 0; i < count; i++ )
		frames_put ( news.frames [ i ], i > 0 ? &news.frames [ i - 1 ] : nullptr, out );

	for ( int32_t slot = 0; slot < FRAMES_PLAYERS_MOST; slot++ )
		slots |= news.early [ slot ].empty ( ) ? 0u : 1u << slot;

	out.bits ( slots, FRAMES_PLAYERS_MOST );

	for ( const stock::list < lathe::input >& run : news.early ) {

		if ( run.empty ( ) )
			continue;

		out.varint ( static_cast < uint64_t > ( run.count ( ) ) );

		for ( int32_t i = 0; i < run.count ( ); i++ )
			inputs_pack ( out, run [ i ], i > 0 ? &run [ i - 1 ] : nullptr );

	}

	out.finish ( );

}

bool net::frames_news_read ( stock::pack_reader& in, const net_catalog& catalog, peer_news& out ) {

	bool news = in.u8 ( ) == MESSAGES_PEER_FRAMES;

	out.tick = static_cast < int64_t > ( in.varint ( ) );
	out.heard = static_cast < int64_t > ( in.varint ( ) );

	uint64_t count = in.varint ( );
	int64_t first = count > 0 ? static_cast < int64_t > ( in.varint ( ) ) : 0;

	if ( !news || in.failed || count > FRAMES_SENT_MOST || out.tick < 0 || out.tick > FRAMES_TICK_MOST || out.heard < 0 || out.heard > FRAMES_TICK_MOST || first < 0 || first > out.tick )
		return false;

	for ( uint64_t i = 0; i < count; i++ ) {

		peer_frame made;

		made.tick = first + static_cast < int64_t > ( i );

		if ( !frames_take ( in, catalog, i > 0 ? &out.frames.back ( ) : nullptr, made ) )
			return false;

		out.frames.push ( stock::move ( made ) );

	}

	uint32_t slots = in.bits ( FRAMES_PLAYERS_MOST );

	for ( int32_t slot = 0; slot < FRAMES_PLAYERS_MOST; slot++ ) {

		uint64_t run = ( slots >> slot & 1 ) != 0 ? in.varint ( ) : 0;

		if ( in.failed || run > FRAMES_EARLY_MOST )
			return false;

		for ( uint64_t i = 0; i < run; i++ ) {

			lathe::input one;

			if ( !inputs_unpack ( in, i > 0 ? &out.early [ slot ].back ( ) : nullptr, one ) )
				return false;

			out.early [ slot ].push ( one );

		}

	}

	return !in.failed;

}

void net::frames_apply ( const peer_frame& one, const net_catalog& catalog, world::world& in ) {

	for ( int32_t slot = 0; slot < FRAMES_PLAYERS_MOST; slot++ ) {

		if ( ( one.left >> slot & 1 ) != 0 )
			ticking_tell ( in, in.types.net_peer, slot, false );

		if ( ( one.joined >> slot & 1 ) != 0 )
			ticking_tell ( in, in.types.net_peer, slot, true );

		if ( ( one.away >> slot & 1 ) != 0 )
			ticking_tell ( in, in.types.net_away, slot, true );

		if ( ( one.back >> slot & 1 ) != 0 )
			ticking_tell ( in, in.types.net_away, slot, false );

	}

	for ( const peer_command& command : one.commands ) {

		const net_event& kind = catalog.events [ command.event ];
		stock::list < uint8_t > bytes = command.bytes;

		if ( kind.sender >= 0 )
			stock::bytes_copy ( bytes.data ( ) + kind.sender, &command.sender, 4 );

		world::events_post ( in, kind.type, bytes.data ( ), kind.size );

	}

	world::query played;
	world::query_walk walk;
	world::query_chunk chunk;

	played.resting = true;
	world::query_add ( played, in.types.net_entity, world::query_access::READ );
	world::query_add ( played, in.types.net_input, world::query_access::WRITE );

	while ( world::query_next ( in, played, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::net_entity who;

			stock::bytes_copy ( &who, chunk.arrays [ 0 ] + static_cast < int64_t > ( r ) * TYPES_NET_ENTITY_SIZE, sizeof ( who ) );

			if ( who.owner >= 0 && who.owner < FRAMES_PLAYERS_MOST && ( one.present >> who.owner & 1 ) != 0 )
				stock::bytes_copy ( chunk.arrays [ 1 ] + static_cast < int64_t > ( r ) * TYPES_NET_INPUT_SIZE, &one.given [ who.owner ], sizeof ( lathe::input ) );

		}

	}

}

void net::frames_asked ( world::world& in, const net_catalog& catalog, bool all, stock::list < peer_command >& out ) {

	for ( int32_t e = 0; e < catalog.events.count ( ); e++ ) {

		const net_event& kind = catalog.events [ e ];
		world::event_queue* queue = kind.flow == TYPES_FLOW_TO_SERVER ? world::events_queue ( in, kind.type ) : nullptr;

		if ( !queue )
			continue;

		stock::list < uint8_t >* made_in [ 2 ] = { &queue->next, &queue->now };

		for ( int32_t i = all ? 1 : 0; i >= 0; i-- ) {

			for ( int32_t at = 0; at + kind.size <= made_in [ i ]->count ( ); at += kind.size ) {

				peer_command made;

				made.event = e;
				made.bytes.add ( made_in [ i ]->data ( ) + at, kind.size );
				out.push ( stock::move ( made ) );

			}

			made_in [ i ]->clear ( );

		}

	}

}

uint64_t net::frames_hash ( world::world& of ) {

	const int32_t types [ 2 ] = { of.types.network, of.types.input };
	stock::list < uint8_t > kept [ 2 ];

	for ( int32_t i = 0; i < 2; i++ ) {

		const world::type_record* record = world::types_at ( of.types, types [ i ] );

		if ( !record )
			continue;

		uint8_t* cell = world::resource_add ( of, types [ i ] );

		kept [ i ].add ( cell, record->size );
		stock::bytes_copy ( cell, record->defaults.data ( ), record->size );

	}

	uint64_t hash = world::snapshot_hash ( of );

	for ( int32_t i = 0; i < 2; i++ )
		if ( !kept [ i ].empty ( ) )
			stock::bytes_copy ( world::resource_write ( of, types [ i ] ), kept [ i ].data ( ), kept [ i ].count ( ) );

	return hash;

}