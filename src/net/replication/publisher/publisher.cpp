#include "net/replication/publisher/publisher.h"
#include "net/replication/spawns/spawns.h"
#include "net/replication/messages/messages.h"
#include "world/queries/queries.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

void net::publisher_start ( publisher& of, const world::world& in, int32_t slots ) {

	of = publisher ( );
	catalog_build ( in.types, of.catalog );
	of.viewers.resize ( slots > 0 ? slots : 1 );

	for ( int32_t i = 0; i < of.viewers.count ( ); i++ )
		of.viewers [ i ].slot = i;

}

void net::publisher_join ( publisher& of, int32_t slot ) {

	if ( slot < 0 || slot >= of.viewers.count ( ) )
		return;

	viewer& made = of.viewers [ slot ];

	made = viewer ( );
	made.slot = slot;
	made.active = true;
	made.records.resize ( PUBLISHER_RECORDS );

}

void net::publisher_leave ( publisher& of, int32_t slot ) {

	if ( slot < 0 || slot >= of.viewers.count ( ) )
		return;

	of.viewers [ slot ] = viewer ( );
	of.viewers [ slot ].slot = slot;

}

void net::publisher_scan ( publisher& of, world::world& in ) {

	if ( of.catalog.net_entity < 0 )
		return;

	for ( published& one : of.entities )
		one.seen = false;

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;
	stock::list < world::entity > fresh;

	world::query_add ( all, of.catalog.net_entity, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		const uint8_t* cells = static_cast < const uint8_t* > ( chunk.arrays [ 0 ] );

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			const uint8_t* cell = cells + static_cast < int64_t > ( r ) * TYPES_NET_ENTITY_SIZE;
			uint32_t id = 0;
			int32_t* row = nullptr;

			stock::bytes_copy ( &id, cell, 4 );
			row = id != 0 ? of.by_net.find ( id ) : nullptr;

			if ( !row || !of.entities [ *row ].alive || of.entities [ *row ].local != chunk.ids [ r ] ) {

				fresh.push ( chunk.ids [ r ] );

				continue;

			}

			published& one = of.entities [ *row ];

			one.seen = true;
			stock::bytes_copy ( &one.owner, cell + 4, 4 );
			stock::bytes_copy ( &one.priority, cell + 8, 4 );
			stock::bytes_copy ( &one.distance, cell + 12, 4 );

		}

	}

	for ( int32_t row = 0; row < of.entities.count ( ); row++ )
		if ( of.entities [ row ].alive && !of.entities [ row ].seen )
			publisher_drop ( of, row );

	for ( world::entity which : fresh ) {

		uint8_t* cell = world::world_write ( in, which, of.catalog.net_entity );

		if ( !cell )
			continue;

		uint32_t net = of.next_net++;
		int32_t row = 0;

		if ( !of.free_rows.empty ( ) ) {

			row = of.free_rows.back ( );
			of.free_rows.pop ( );
			of.entities [ row ] = published ( );

		} else {

			row = of.entities.count ( );
			of.entities.push ( published ( ) );

		}

		published& one = of.entities [ row ];

		stock::bytes_copy ( cell, &net, 4 );
		one.net = net;
		one.local = which;
		one.alive = true;
		one.seen = true;
		stock::bytes_copy ( &one.owner, cell + 4, 4 );
		stock::bytes_copy ( &one.priority, cell + 8, 4 );
		stock::bytes_copy ( &one.distance, cell + 12, 4 );
		of.by_net.set ( net, row );
		ids_set ( of.ids, which, net );

	}

}

void net::publisher_drop ( publisher& of, int32_t row ) {

	published& one = of.entities [ row ];

	for ( viewer& seen : of.viewers ) {

		viewer_entity* known = seen.active ? publisher_viewed ( seen, one.net, false ) : nullptr;

		if ( !known )
			continue;

		if ( known->spawned ) {

			outgoing gone;
			stock::pack_writer message;

			message.u8 ( MESSAGES_DESPAWN );
			message.varint ( one.net );
			gone.slot = seen.slot;
			gone.bytes = stock::move ( message.bytes );
			of.reliable.push ( stock::move ( gone ) );
			seen.despawned++;

		}

		known->spawned = false;
		known->baseline = 0;
		known->net = 0;
		seen.index.remove ( one.net );

	}

	ids_drop ( of.ids, one.net );
	of.by_net.remove ( one.net );
	one = published ( );
	of.free_rows.push ( row );

}

void net::publisher_capture ( publisher& of, const world::world& in ) {

	of.snapshot++;

	entity_state read;

	for ( published& one : of.entities ) {

		if ( !one.alive )
			continue;

		const world::entity_slot* slot = world::entities_slot ( in.entities, one.local );

		if ( !slot )
			continue;

		bool dirty = one.history.empty ( ) || slot->table != one.table || slot->chunk != one.chunk || publisher_chunk_dirty ( of, in, slot->table, slot->chunk );

		if ( !dirty )
			continue;

		one.table = slot->table;
		one.chunk = slot->chunk;
		state_read ( in, of.catalog, one.local, of.ids, read );

		if ( in.types.position >= 0 ) {

			const uint8_t* place = world::world_read ( in, one.local, in.types.position );

			one.placed = place != nullptr;

			if ( place )
				stock::bytes_copy ( one.place, place, 24 );

		}

		if ( !one.history.empty ( ) && state_same ( one.history.back ( ).state, read ) )
			continue;

		if ( one.history.count ( ) >= PUBLISHER_HISTORY )
			one.history.remove ( 0 );

		published_state kept;

		kept.snapshot = of.snapshot;
		kept.state = read;
		one.history.push ( stock::move ( kept ) );
		one.changed_at = of.snapshot;

	}

	of.captured_stamp = in.tick;

}

bool net::publisher_chunk_dirty ( const publisher& of, const world::world& in, int32_t table, int32_t chunk ) {

	const world::table& rows = in.tables [ table ];

	if ( chunk < 0 || chunk >= rows.chunks.count ( ) )
		return true;

	const world::table_chunk& place = rows.chunks [ chunk ];

	for ( int32_t c = 0; c < rows.columns.count ( ); c++ )
		if ( ( catalog_of ( of.catalog, rows.columns [ c ].type ) != CATALOG_NONE || rows.columns [ c ].type == in.types.position ) && place.written [ c ] >= of.captured_stamp )
			return true;

	return false;

}

void net::publisher_views ( publisher& of, const world::world& in, int32_t slot ) {

	if ( slot < 0 || slot >= of.viewers.count ( ) || !of.viewers [ slot ].active )
		return;

	viewer& seen = of.viewers [ slot ];

	seen.has_eye = false;

	for ( const published& one : of.entities ) {

		if ( one.alive && one.owner == slot && one.placed ) {

			seen.eye [ 0 ] = one.place [ 0 ];
			seen.eye [ 1 ] = one.place [ 1 ];
			seen.eye [ 2 ] = one.place [ 2 ];
			seen.has_eye = true;

			break;

		}

	}

	for ( const published& one : of.entities ) {

		if ( !one.alive )
			continue;

		viewer_entity* known = publisher_viewed ( seen, one.net, false );
		bool was = known && known->spawned;
		bool relevant = publisher_relevant ( of, one, seen, was );

		if ( relevant && !was ) {

			known = publisher_viewed ( seen, one.net, true );
			known->spawned = true;
			known->baseline = 0;
			known->epoch = of.snapshot;
			known->waiting = 0.0;

			outgoing made;
			stock::pack_writer message;

			spawn_write ( in, one.local, one.net, one.owner, of.ids, message );
			message.finish ( );
			made.slot = slot;
			made.bytes = stock::move ( message.bytes );
			of.reliable.push ( stock::move ( made ) );
			seen.spawned++;

		} else if ( !relevant && was ) {

			outgoing gone;
			stock::pack_writer message;

			message.u8 ( MESSAGES_DESPAWN );
			message.varint ( one.net );
			gone.slot = slot;
			gone.bytes = stock::move ( message.bytes );
			of.reliable.push ( stock::move ( gone ) );
			known->spawned = false;
			known->baseline = 0;
			seen.despawned++;

		}

	}

}

bool net::publisher_relevant ( const publisher& of, const published& one, const viewer& seen, bool was ) {

	double limit = one.distance > 0.0f ? static_cast < double > ( one.distance ) : static_cast < double > ( of.relevance );

	if ( limit <= 0.0 || one.owner == seen.slot || !seen.has_eye || !one.placed )
		return true;

	if ( was )
		limit *= PUBLISHER_KEEP;

	double dx = one.place [ 0 ] - seen.eye [ 0 ];
	double dy = one.place [ 1 ] - seen.eye [ 1 ];
	double dz = one.place [ 2 ] - seen.eye [ 2 ];

	return dx * dx + dy * dy + dz * dz <= limit * limit;

}

net::viewer_entity* net::publisher_viewed ( viewer& of, uint32_t net, bool make ) {

	int32_t* found = of.index.find ( net );

	if ( found )
		return &of.entities [ *found ];

	if ( !make )
		return nullptr;

	for ( int32_t i = 0; i < of.entities.count ( ); i++ ) {

		if ( of.entities [ i ].net == 0 ) {

			of.entities [ i ] = viewer_entity ( );
			of.entities [ i ].net = net;
			of.index.set ( net, i );

			return &of.entities [ i ];

		}

	}

	viewer_entity made;

	made.net = net;
	of.entities.push ( made );
	of.index.set ( net, of.entities.count ( ) - 1 );

	return &of.entities.back ( );

}

int32_t net::publisher_write ( publisher& of, int32_t slot, int64_t server_tick, uint32_t input_ack, int32_t budget, stock::pack_writer& out ) {

	out.clear ( );

	if ( slot < 0 || slot >= of.viewers.count ( ) || !of.viewers [ slot ].active )
		return 0;

	viewer& seen = of.viewers [ slot ];

	out.u8 ( MESSAGES_SNAPSHOT );
	out.varint ( of.snapshot );
	out.varint ( static_cast < uint64_t > ( server_tick ) );
	out.varint ( input_ack );

	int32_t count_at = out.bytes.count ( );

	out.u16 ( 0 );
	of.order.clear ( );

	for ( int32_t i = 0; i < seen.entities.count ( ); i++ ) {

		viewer_entity& known = seen.entities [ i ];

		if ( !known.spawned || known.net == 0 )
			continue;

		const published* one = publisher_find ( of, known.net );

		if ( !one || one->history.empty ( ) || ( known.baseline != 0 && one->changed_at <= known.baseline ) )
			continue;

		double weight = static_cast < double > ( one->priority > 0.0f ? one->priority : 0.01f );

		if ( one->owner == slot )
			weight *= PUBLISHER_OWNED_WEIGHT;

		if ( seen.has_eye && one->placed ) {

			double dx = one->place [ 0 ] - seen.eye [ 0 ];
			double dy = one->place [ 1 ] - seen.eye [ 1 ];
			double dz = one->place [ 2 ] - seen.eye [ 2 ];

			weight *= 1.0 + PUBLISHER_NEAR / ( 1.0 + stock::sqrt ( dx * dx + dy * dy + dz * dz ) );

		}

		known.waiting += weight;
		of.order.push ( i );

	}

	stock::sort_stable ( of.order, [ & ] ( int32_t a, int32_t b ) {

		const viewer_entity& left = seen.entities [ a ];
		const viewer_entity& right = seen.entities [ b ];

		return left.waiting > right.waiting || ( left.waiting == right.waiting && left.net < right.net );

	} );

	snapshot_record& record = seen.records [ of.snapshot % PUBLISHER_RECORDS ];

	record.snapshot = of.snapshot;
	record.used = true;
	record.included.clear ( );

	int32_t misses = 0;

	for ( int32_t i : of.order ) {

		viewer_entity& known = seen.entities [ i ];
		const published* one = publisher_find ( of, known.net );
		const entity_state* base = known.baseline != 0 && of.snapshot - known.baseline <= PUBLISHER_BASELINE_MOST ? publisher_state_at ( *one, known.baseline ) : nullptr;
		int32_t mark_bytes = out.bytes.count ( );
		uint64_t mark_scratch = out.scratch;
		int32_t mark_pending = out.pending;

		out.varint ( known.net );
		out.varint ( base ? of.snapshot - known.baseline : 0 );
		state_encode ( out, of.catalog, one->history.back ( ).state, base );

		if ( out.byte_count ( ) > budget ) {

			out.bytes.cut ( mark_bytes );
			out.scratch = mark_scratch;
			out.pending = mark_pending;

			if ( ++misses >= PUBLISHER_MISSES_MOST )
				break;

			continue;

		}

		record.included.push ( known.net );
		known.waiting = 0.0;

	}

	out.finish ( );
	out.bytes [ count_at ] = static_cast < uint8_t > ( record.included.count ( ) );
	out.bytes [ count_at + 1 ] = static_cast < uint8_t > ( record.included.count ( ) >> 8 );
	seen.last_bytes = out.bytes.count ( );
	seen.last_entities = record.included.count ( );
	seen.last_waiting = of.order.count ( ) - record.included.count ( );

	return record.included.count ( );

}

void net::publisher_ack ( publisher& of, int32_t slot, uint32_t newest, uint32_t bits ) {

	if ( slot < 0 || slot >= of.viewers.count ( ) || !of.viewers [ slot ].active || newest == 0 )
		return;

	viewer& seen = of.viewers [ slot ];

	publisher_ack_one ( of, seen, newest );

	for ( uint32_t i = 0; i < 32; i++ )
		if ( ( bits & ( 1u << i ) ) != 0 && newest > i + 1 )
			publisher_ack_one ( of, seen, newest - 1 - i );

	if ( newest > seen.acked && newest <= of.snapshot )
		seen.acked = newest;

}

void net::publisher_ack_one ( publisher& of, viewer& seen, uint32_t snapshot ) {

	if ( seen.records.count ( ) != PUBLISHER_RECORDS )
		return;

	snapshot_record& record = seen.records [ snapshot % PUBLISHER_RECORDS ];

	if ( !record.used || record.snapshot != snapshot )
		return;

	for ( uint32_t net : record.included ) {

		viewer_entity* known = publisher_viewed ( seen, net, false );

		if ( known && known->spawned && snapshot >= known->epoch && snapshot > known->baseline )
			known->baseline = snapshot;

	}

	record.used = false;
	record.included.clear ( );

}

const net::entity_state* net::publisher_state_at ( const published& one, uint32_t snapshot ) {

	for ( int32_t i = one.history.count ( ) - 1; i >= 0; i-- )
		if ( one.history [ i ].snapshot <= snapshot )
			return &one.history [ i ].state;

	return nullptr;

}

net::published* net::publisher_find ( publisher& of, uint32_t net ) {

	int32_t* row = of.by_net.find ( net );

	return row && of.entities [ *row ].alive ? &of.entities [ *row ] : nullptr;

}