#include "net/replication/mirror/mirror.h"
#include "net/replication/lending/lending.h"
#include "net/replication/spawns/spawns.h"
#include "net/replication/messages/messages.h"
#include "world/queries/queries.h"
#include "stock/memory/bytes/bytes.h"

void net::mirror_start ( mirror& of, world::world& in ) {

	of = mirror ( );
	catalog_build ( in.types, of.catalog );

	if ( of.catalog.net_entity < 0 )
		return;

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;
	stock::list < world::entity > authored;

	all.resting = true;
	world::query_add ( all, of.catalog.net_entity, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			authored.push ( chunk.ids [ r ] );

	for ( world::entity which : authored )
		world::world_destroy ( in, which );

}

bool net::mirror_take ( mirror& of, world::world& in, const uint8_t* bytes, int32_t size ) {

	if ( !bytes || size < 1 )
		return false;

	if ( bytes [ 0 ] == MESSAGES_SNAPSHOT )
		return mirror_snapshot ( of, in, bytes, size );

	if ( bytes [ 0 ] == MESSAGES_SPAWN )
		return mirror_spawn ( of, in, bytes, size );

	if ( bytes [ 0 ] == MESSAGES_DESPAWN )
		return mirror_despawn ( of, in, bytes, size );

	if ( bytes [ 0 ] == MESSAGES_TURNED )
		return mirror_turn ( of, in, bytes, size );

	return false;

}

bool net::mirror_snapshot ( mirror& of, world::world& in, const uint8_t* bytes, int32_t size ) {

	stock::pack_reader reader ( bytes, size );

	reader.u8 ( );

	uint64_t snapshot = reader.varint ( );
	uint64_t tick = reader.varint ( );
	uint64_t acked = reader.varint ( );
	float load = static_cast < float > ( reader.u8 ( ) ) / MESSAGES_LOAD_ONE;
	uint32_t answers = of.catalog.guessing ? reader.u16 ( ) : 0;
	uint32_t counted = reader.u16 ( );
	uint32_t facts = counted >> MESSAGES_FACTS_AT;
	uint32_t count = counted & MESSAGES_INCLUDED_MOST;
	lathe::flow flow;
	halt last;
	bool fine = halting_read ( reader, facts, static_cast < int64_t > ( tick ), flow, last );

	if ( !fine || reader.failed || snapshot == 0 || snapshot > 0xFFFFFFFFull || acked > 0xFFFFFFFFull ) {

		of.broken++;

		return false;

	}

	uint32_t number = static_cast < uint32_t > ( snapshot );

	if ( mirror_seen ( of, number ) )
		return true;

	of.scratch.clear ( );

	for ( uint32_t i = 0; i < count; i++ ) {

		uint64_t net = reader.varint ( );
		uint64_t distance = reader.varint ( );
		const entity_state* base = nullptr;

		if ( reader.failed || net == 0 || net > 0xFFFFFFFFull || distance >= snapshot ) {

			of.broken++;

			return false;

		}

		if ( distance != 0 ) {

			mirrored* known = mirror_find ( of, static_cast < uint32_t > ( net ), false );

			base = known ? mirror_state_of ( *known, number - static_cast < uint32_t > ( distance ) ) : nullptr;

			if ( !base ) {

				of.broken++;

				return false;

			}

		}

		decoded made;

		made.net = static_cast < uint32_t > ( net );

		if ( !state_decode ( reader, of.catalog, base, made.state ) ) {

			of.broken++;

			return false;

		}

		of.scratch.push ( stock::move ( made ) );

	}

	bool newer = of.newest == 0 || number > of.newest;

	mirror_note ( of, number );

	if ( newer ) {

		of.server_tick = static_cast < int64_t > ( tick );
		of.input_ack = static_cast < uint32_t > ( acked );
		of.answers = static_cast < uint16_t > ( answers );
		of.server_load = load;
		of.own_left = ( facts & MESSAGES_OWN_LEFT ) != 0;
		of.told_all = ( facts & MESSAGES_TOLD_ALL ) != 0;
		of.flow = flow;

		if ( last.from > 0 )
			halting_take ( of.still, last );

	}

	for ( decoded& one : of.scratch ) {

		mirrored* known = mirror_find ( of, one.net, true );

		if ( !known )
			continue;

		mirror_keep ( *known, number, one.state );

		if ( known->spawned && !known->ahead && of.apply && number > known->applied && ( of.slot < 0 || known->owner != of.slot ) ) {

			lent_state held;
			bool lent = of.slot >= 0 && lending_slot ( in, known->local ) == of.slot;

			lending_get ( in, known->local, held );
			state_write ( in, of.catalog, known->local, one.state, of.ids );
			known->applied = number;

			if ( lent && lending_slot ( in, known->local ) == of.slot )
				lending_put ( in, known->local, held );

		}

	}

	of.snapshots++;
	of.bytes += size;
	of.last_size = size;

	if ( of.snapshots % 64 == 0 )
		mirror_prune ( of, in );

	return true;

}

bool net::mirror_spawn ( mirror& of, world::world& in, const uint8_t* bytes, int32_t size ) {

	stock::pack_reader reader ( bytes, size );
	uint32_t net = 0;
	int32_t owner = -1;
	world::entity made;

	if ( !spawn_read ( reader, in, of.ids, net, owner, made ) ) {

		if ( made.valid ( ) )
			world::world_destroy ( in, made );

		of.broken++;

		return false;

	}

	mirrored* known = mirror_find ( of, net, true );

	if ( !known ) {

		world::world_destroy ( in, made );

		return false;

	}

	if ( known->spawned && world::entities_alive ( in.entities, known->local ) )
		world::world_destroy ( in, known->local );

	known->local = made;
	known->spawned = true;
	known->owner = owner;
	known->applied = 0;
	known->ahead = false;
	ids_set ( of.ids, made, net );

	uint8_t* cell = of.catalog.net_entity >= 0 ? world::world_has ( in, made, of.catalog.net_entity ) ? world::world_write ( in, made, of.catalog.net_entity ) : world::world_add ( in, made, of.catalog.net_entity ) : nullptr;

	if ( cell ) {

		stock::bytes_copy ( cell, &net, 4 );
		stock::bytes_copy ( cell + 4, &owner, 4 );

	}

	const published_state* newest = mirror_newest ( *known );

	if ( newest && of.apply ) {

		state_write ( in, of.catalog, made, newest->state, of.ids );
		known->applied = newest->snapshot;

	}

	of.spawns++;

	return true;

}

bool net::mirror_despawn ( mirror& of, world::world& in, const uint8_t* bytes, int32_t size ) {

	stock::pack_reader reader ( bytes, size );

	reader.u8 ( );

	uint64_t net = reader.varint ( );

	if ( reader.failed || net == 0 || net > 0xFFFFFFFFull ) {

		of.broken++;

		return false;

	}

	mirror_forget ( of, in, static_cast < uint32_t > ( net ) );
	of.despawns++;

	return true;

}

bool net::mirror_turn ( mirror& of, world::world& in, const uint8_t* bytes, int32_t size ) {

	stock::pack_reader reader ( bytes, size );

	reader.u8 ( );

	uint64_t net = reader.varint ( );
	uint8_t on = reader.u8 ( );

	if ( reader.failed || net == 0 || net > 0xFFFFFFFFull || on > 1 ) {

		of.broken++;

		return false;

	}

	mirrored* known = mirror_find ( of, static_cast < uint32_t > ( net ), false );

	if ( !known || !known->spawned )
		return false;

	if ( on == 1 )
		world::world_remove ( in, known->local, in.types.switched_off );
	else
		world::world_add ( in, known->local, in.types.switched_off );

	return true;

}

bool net::mirror_note ( mirror& of, uint32_t snapshot ) {

	if ( of.newest == 0 ) {

		of.newest = snapshot;
		of.bits = 0;

		return true;

	}

	if ( snapshot == of.newest )
		return false;

	if ( snapshot > of.newest ) {

		uint32_t shift = snapshot - of.newest;

		of.bits = shift < 32 ? ( of.bits << shift ) | ( 1u << ( shift - 1 ) ) : shift == 32 ? 1u << 31 : 0u;
		of.newest = snapshot;

		return true;

	}

	uint32_t back = of.newest - snapshot;

	if ( back > 32 )
		return false;

	uint32_t bit = 1u << ( back - 1 );

	if ( ( of.bits & bit ) != 0 )
		return false;

	of.bits |= bit;

	return true;

}

bool net::mirror_seen ( const mirror& of, uint32_t snapshot ) {

	if ( of.newest == 0 )
		return false;

	if ( snapshot == of.newest )
		return true;

	if ( snapshot > of.newest )
		return false;

	uint32_t back = of.newest - snapshot;

	return back > 32 || ( of.bits & ( 1u << ( back - 1 ) ) ) != 0;

}

void net::mirror_ack ( const mirror& of, stock::pack_writer& out ) {

	out.u8 ( MESSAGES_ACK );
	out.varint ( of.newest );
	out.u32 ( of.bits );

}

net::mirrored* net::mirror_find ( mirror& of, uint32_t net, bool make ) {

	int32_t* row = of.by_net.find ( net );

	if ( row )
		return &of.entities [ *row ];

	if ( !make || of.by_net.count ( ) >= MIRROR_ENTITIES_MOST )
		return nullptr;

	int32_t at = 0;

	if ( !of.free_rows.empty ( ) ) {

		at = of.free_rows.back ( );
		of.free_rows.pop ( );
		of.entities [ at ] = mirrored ( );

	} else {

		at = of.entities.count ( );
		of.entities.push ( mirrored ( ) );

	}

	of.entities [ at ].net = net;
	of.by_net.set ( net, at );

	return &of.entities [ at ];

}

const net::entity_state* net::mirror_state_of ( const mirrored& one, uint32_t snapshot ) {

	for ( const published_state& kept : one.received )
		if ( kept.snapshot == snapshot )
			return &kept.state;

	return nullptr;

}

const net::published_state* net::mirror_newest ( const mirrored& one ) {

	const published_state* newest = nullptr;

	for ( const published_state& kept : one.received )
		if ( !newest || kept.snapshot > newest->snapshot )
			newest = &kept;

	return newest;

}

void net::mirror_keep ( mirrored& one, uint32_t snapshot, const entity_state& state ) {

	for ( const published_state& kept : one.received )
		if ( kept.snapshot == snapshot )
			return;

	if ( one.received.count ( ) >= MIRROR_RING ) {

		int32_t oldest = 0;

		for ( int32_t i = 1; i < one.received.count ( ); i++ )
			if ( one.received [ i ].snapshot < one.received [ oldest ].snapshot )
				oldest = i;

		one.received.remove_fast ( oldest );

	}

	published_state made;

	made.snapshot = snapshot;
	made.state = state;
	one.received.push ( stock::move ( made ) );

	if ( snapshot > one.newest )
		one.newest = snapshot;

}

void net::mirror_forget ( mirror& of, world::world& in, uint32_t net ) {

	int32_t* row = of.by_net.find ( net );

	if ( !row )
		return;

	int32_t at = *row;
	mirrored& one = of.entities [ at ];

	if ( one.spawned && world::entities_alive ( in.entities, one.local ) )
		world::world_destroy ( in, one.local );

	ids_drop ( of.ids, net );
	of.by_net.remove ( net );
	one = mirrored ( );
	of.free_rows.push ( at );

}

void net::mirror_prune ( mirror& of, world::world& in ) {

	stock::list < uint32_t > stale;

	for ( const mirrored& one : of.entities )
		if ( one.net != 0 && !one.spawned && one.newest + MIRROR_STALE < of.newest )
			stale.push ( one.net );

	for ( uint32_t net : stale )
		mirror_forget ( of, in, net );

}