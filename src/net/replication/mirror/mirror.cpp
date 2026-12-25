#include "net/replication/mirror/mirror.h"
#include "net/replication/lending/lending.h"
#include "net/replication/spawns/spawns.h"
#include "net/replication/messages/messages.h"
#include "net/replication/parentage/parentage.h"
#include "world/layouts/own/own.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"
#include "stock/memory/bytes/bytes.h"

void net::mirror_start ( mirror& of, world::world& in ) {

	of = mirror ( );
	catalog_build ( in.types, of.catalog );
	mirror_clear ( of, in );

}

void net::mirror_clear ( const mirror& of, world::world& in ) {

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
			if ( ids_net ( of.ids, chunk.ids [ r ] ) == 0 )
				authored.push ( chunk.ids [ r ] );

	for ( world::entity which : authored )
		if ( world::entities_alive ( in.entities, which ) )
			world::hierarchy_destroy_tree ( in, which );

}

void net::mirror_settle ( mirror& of, world::world& in ) {

	mirror_clear ( of, in );

	for ( mirrored& one : of.entities ) {

		if ( !one.spawned || one.ahead || ( of.slot >= 0 && one.owner == of.slot ) )
			continue;

		one.applied = 0;

		const published_state* newest = mirror_due ( of, in, one );

		if ( newest )
			mirror_apply ( of, in, one, *newest );

	}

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

	stock::list < mirrored* > due;

	for ( const decoded& one : of.scratch ) {

		mirrored* known = mirror_find ( of, one.net, true );

		if ( known )
			mirror_keep ( *known, number, one.state );

	}

	for ( const decoded& one : of.scratch ) {

		mirrored* known = mirror_find ( of, one.net, false );
		const published_state* newest = known && ( of.slot < 0 || known->owner != of.slot ) ? mirror_due ( of, in, *known ) : nullptr;

		if ( !newest )
			continue;

		parentage_loosen ( in, known->local, newest->state.link, of.ids );
		due.push ( known );

	}

	for ( mirrored* one : due ) {

		const published_state* newest = mirror_due ( of, in, *one );

		if ( newest )
			mirror_apply ( of, in, *one, *newest );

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
	stock::list < unmet_link > unmet;
	spawned made;

	if ( !spawn_read ( reader, in, of.ids, made, unmet ) ) {

		if ( made.made.valid ( ) )
			world::world_destroy ( in, made.made );

		of.broken++;

		return false;

	}

	mirrored* known = mirror_find ( of, made.net, true );

	if ( !known ) {

		world::world_destroy ( in, made.made );

		return false;

	}

	if ( known->spawned )
		mirror_release ( of, in, known->local );

	known->local = made.made;
	known->spawned = true;
	known->part = ( made.facts & SPAWNS_PART ) != 0;
	known->owner = made.owner;
	known->applied = 0;
	known->ahead = false;
	ids_set ( of.ids, made.made, made.net );

	if ( known->part ) {

		world::cells_put ( in, made.made, in.types.net_part, world::own_net_part { made.net, 1 } );

	} else {

		lathe::net_entity tag;

		world::cells_read ( in, made.made, of.catalog.net_entity, tag );
		tag.id = made.net;
		tag.owner = made.owner;
		world::cells_put ( in, made.made, of.catalog.net_entity, tag );

	}

	if ( parentage_known ( in, made.link, of.ids ) )
		parentage_write ( in, made.made, made.link, of.ids );

	if ( ( made.facts & SPAWNS_OFF ) != 0 )
		world::world_add ( in, made.made, in.types.switched_off );

	for ( int32_t i = 0; i < unmet.count ( ) && of.unmet.count ( ) < STATES_UNMET_MOST; i++ )
		of.unmet.push ( unmet [ i ] );

	const published_state* newest = mirror_due ( of, in, *known );

	if ( newest )
		mirror_apply ( of, in, *known, *newest );

	mirror_meet ( of, in, made.net );
	of.spawns++;

	return true;

}

const net::published_state* net::mirror_due ( mirror& of, const world::world& in, const mirrored& one ) {

	const published_state* newest = mirror_newest ( one );

	if ( !one.spawned || one.ahead || !of.apply || !newest || newest->snapshot <= one.applied )
		return nullptr;

	if ( parentage_known ( in, newest->state.link, of.ids ) )
		return newest;

	if ( !of.waiting.has ( one.net ) )
		of.waiting.push ( one.net );

	return nullptr;

}

void net::mirror_apply ( mirror& of, world::world& in, mirrored& one, const published_state& from ) {

	lent_state held;
	bool lent = of.slot >= 0 && lending_slot ( in, one.local ) == of.slot;

	for ( int32_t i = of.unmet.count ( ) - 1; i >= 0; i-- )
		if ( of.unmet [ i ].holder == one.local && catalog_of ( of.catalog, of.unmet [ i ].type ) != CATALOG_NONE )
			of.unmet.remove_fast ( i );

	lending_get ( in, one.local, held );
	state_write ( in, of.catalog, one.local, from.state, of.ids, &of.unmet );
	one.applied = from.snapshot;

	if ( lent && lending_slot ( in, one.local ) == of.slot )
		lending_put ( in, one.local, held );

}

void net::mirror_meet ( mirror& of, world::world& in, uint32_t net ) {

	world::entity made = ids_local ( of.ids, net );

	for ( int32_t i = of.unmet.count ( ) - 1; i >= 0; i-- ) {

		unmet_link one = of.unmet [ i ];

		if ( one.net != net )
			continue;

		uint8_t* cell = world::world_write ( in, one.holder, one.type );

		if ( cell )
			stock::bytes_copy ( cell + one.offset, &made, 8 );

		of.unmet.remove_fast ( i );

	}

	for ( int32_t i = of.waiting.count ( ) - 1; i >= 0; i-- ) {

		mirrored* one = mirror_find ( of, of.waiting [ i ], false );
		bool own = one && ( one->ahead || ( of.slot >= 0 && one->owner == of.slot ) );
		const published_state* newest = one && !own ? mirror_due ( of, in, *one ) : nullptr;

		if ( newest )
			mirror_apply ( of, in, *one, *newest );

		if ( newest || own || !one || !one->spawned )
			of.waiting.remove_fast ( i );

	}

}

void net::mirror_release ( mirror& of, world::world& in, world::entity which ) {

	stock::list < world::entity > open;
	stock::list < world::entity > known;

	open.push ( which );

	for ( int32_t at = 0; at < open.count ( ); at++ ) {

		const world::entity* below = nullptr;
		int32_t count = world::hierarchy_children ( in, open [ at ], below );

		for ( int32_t i = 0; i < count; i++ )
			( ids_net ( of.ids, below [ i ] ) != 0 ? known : open ).push ( below [ i ] );

	}

	for ( world::entity one : known )
		world::transforms_attach ( in, one, world::entity ( ), true );

	for ( int32_t i = of.unmet.count ( ) - 1; i >= 0; i-- )
		if ( of.unmet [ i ].holder == which )
			of.unmet.remove_fast ( i );

	world::hierarchy_destroy_tree ( in, which );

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

	if ( one.spawned )
		mirror_release ( of, in, one.local );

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