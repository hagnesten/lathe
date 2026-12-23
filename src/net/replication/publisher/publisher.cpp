#include "net/replication/publisher/publisher.h"
#include "net/replication/spawns/spawns.h"
#include "net/replication/messages/messages.h"
#include "net/replication/parentage/parentage.h"
#include "world/cells/cells.h"
#include "world/layouts/own/own.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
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

	const int32_t kinds [ 2 ] = { of.catalog.net_entity, in.types.net_part };
	const int64_t sizes [ 2 ] = { TYPES_NET_ENTITY_SIZE, sizeof ( world::own_net_part ) };
	stock::list < world::entity > fresh;

	if ( of.catalog.net_entity < 0 )
		return;

	if ( !of.numbered )
		parentage_mark ( in );

	for ( published& one : of.entities )
		one.seen = false;

	for ( int32_t k = 0; k < 2; k++ ) {

		world::query all;
		world::query_walk walk;
		world::query_chunk chunk;

		all.resting = true;
		world::query_add ( all, kinds [ k ], world::query_access::READ );

		if ( k == 1 )
			world::query_add ( all, kinds [ 0 ], world::query_access::WITHOUT );

		while ( world::query_next ( in, all, walk, chunk ) ) {

			for ( int32_t r = 0; r < chunk.count; r++ ) {

				const uint8_t* cell = static_cast < const uint8_t* > ( chunk.arrays [ 0 ] ) + r * sizes [ k ];
				uint32_t id = 0;

				stock::bytes_copy ( &id, cell, 4 );

				const int32_t* row = id != 0 ? of.by_net.find ( id ) : nullptr;

				if ( row && of.entities [ *row ].alive && of.entities [ *row ].local == chunk.ids [ r ] )
					publisher_tag ( of.entities [ *row ], cell, k == 1 );
				else
					fresh.push ( chunk.ids [ r ] );

			}

		}

	}

	for ( int32_t i = of.held.count ( ) - 1; i >= 0; i-- )
		if ( of.entities [ of.held [ i ] ].above >= 0 && !of.entities [ of.held [ i ] ].seen )
			publisher_drop ( of, of.held [ i ] );

	for ( int32_t row = 0; row < of.entities.count ( ); row++ )
		if ( of.entities [ row ].alive && !of.entities [ row ].seen )
			publisher_drop ( of, row );

	for ( world::entity which : fresh ) {

		bool part = parentage_part ( in, which );
		uint8_t* cell = world::world_write ( in, which, kinds [ part ? 1 : 0 ] );

		if ( !cell )
			continue;

		uint32_t net = 0;
		int32_t row = 0;

		if ( of.numbered )
			stock::bytes_copy ( &net, cell, 4 );
		else
			net = of.next_net++;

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
		publisher_tag ( one, cell, part );
		of.by_net.set ( net, row );
		ids_set ( of.ids, which, net );

	}

	publisher_hold ( of, in );

}

void net::publisher_tag ( published& one, const uint8_t* cell, bool part ) {

	one.seen = true;
	one.part = part;

	if ( part )
		return;

	stock::bytes_copy ( &one.owner, cell + 4, 4 );
	stock::bytes_copy ( &one.priority, cell + 8, 4 );
	stock::bytes_copy ( &one.distance, cell + 12, 4 );

}

void net::publisher_hold ( publisher& of, const world::world& in ) {

	stock::list < int32_t > depths;

	of.held.clear ( );
	depths.resize ( of.entities.count ( ) );

	for ( int32_t row = 0; row < of.entities.count ( ); row++ ) {

		published& one = of.entities [ row ];
		world::entity above = one.alive ? world::hierarchy_parent ( in, one.local ) : world::entity ( );
		const int32_t* holder = above.valid ( ) ? of.by_net.find ( ids_net ( of.ids, above ) ) : nullptr;

		one.above = holder ? *holder : -1;
		depths [ row ] = holder ? parentage_depth ( in, one.local ) : 0;

		if ( one.alive && !holder )
			of.held.push ( row );

	}

	int32_t apart = of.held.count ( );

	for ( int32_t row = 0; row < of.entities.count ( ); row++ )
		if ( of.entities [ row ].alive && of.entities [ row ].above >= 0 )
			of.held.push ( row );

	if ( of.held.count ( ) == apart )
		return;

	stock::sort_stable ( of.held, [ & ] ( int32_t a, int32_t b ) {

		return depths [ a ] < depths [ b ];

	} );

	for ( int32_t row : of.held ) {

		published& one = of.entities [ row ];

		if ( !one.part || one.above < 0 )
			continue;

		one.owner = of.entities [ one.above ].owner;
		one.priority = of.entities [ one.above ].priority;
		one.distance = of.entities [ one.above ].distance;

	}

}

void net::publisher_drop ( publisher& of, int32_t row ) {

	published& one = of.entities [ row ];

	for ( viewer& seen : of.viewers ) {

		if ( row >= seen.entities.count ( ) )
			continue;

		if ( seen.entities [ row ].spawned )
			publisher_away ( of, seen, row );

		seen.entities [ row ] = viewer_entity ( );

	}

	of.sight.pairs.clear ( );
	ids_drop ( of.ids, one.net );
	of.by_net.remove ( one.net );
	one = published ( );
	of.free_rows.push ( row );

}

void net::publisher_capture ( publisher& of, const world::world& in, int64_t tick, double step ) {

	int64_t ran = static_cast < int64_t > ( halting_ran ( of.still, static_cast < double > ( tick ) ) );

	of.snapshot++;
	of.flow = lathe::flow ( );
	world::cells_resource ( in, in.types.flow, of.flow );

	entity_state read;

	for ( published& one : of.entities ) {

		if ( !one.alive )
			continue;

		const world::entity_slot* slot = world::entities_slot ( in.entities, one.local );

		if ( !slot )
			continue;

		figure acting;

		if ( !one.history.empty ( ) )
			acting = one.history.back ( ).state.acting;

		if ( in.types.animator_3d >= 0 && world::world_has ( in, one.local, in.types.animator_3d ) )
			figures_capture ( in, one.local, ran, step, one.acting, acting );

		bool under = world::world_has ( in, one.local, in.types.parent );
		bool moved = under && !one.history.empty ( ) && !parentage_same ( one.history.back ( ).state.link, parentage_read ( in, one.local, of.ids ) );
		bool dirty = one.history.empty ( ) || moved || !figures_same ( one.history.back ( ).state.acting, acting ) || slot->table != one.table || slot->chunk != one.chunk || publisher_chunk_dirty ( of, in, slot->table, slot->chunk );

		if ( dirty || under )
			publisher_stand ( one, in );

		if ( !dirty )
			continue;

		one.table = slot->table;
		one.chunk = slot->chunk;
		state_read ( in, of.catalog, one.local, of.ids, read );
		read.acting = acting;

		if ( !one.history.empty ( ) && state_same ( one.history.back ( ).state, read ) )
			continue;

		if ( one.history.count ( ) >= PUBLISHER_HISTORY )
			one.history.remove ( 0 );

		published_state kept;

		kept.snapshot = of.snapshot;
		kept.state = read;
		one.history.push ( stock::move ( kept ) );
		one.changed_at = of.snapshot;
		one.changes_made = 0;

	}

	of.captured_stamp = in.tick;

}

void net::publisher_stand ( published& one, const world::world& in ) {

	const uint8_t* place = in.types.position >= 0 ? world::world_read ( in, one.local, in.types.position ) : nullptr;

	one.placed = place != nullptr;

	if ( !place )
		return;

	world::placed_transform stood = world::transforms_world ( in, one.local );

	stock::bytes_copy ( one.place, &stood.position, 24 );

}

bool net::publisher_chunk_dirty ( const publisher& of, const world::world& in, int32_t table, int32_t chunk ) {

	const world::table& rows = in.tables [ table ];

	if ( chunk < 0 || chunk >= rows.chunks.count ( ) )
		return true;

	const world::table_chunk& place = rows.chunks [ chunk ];

	for ( int32_t c = 0; c < rows.columns.count ( ); c++ )
		if ( ( catalog_of ( of.catalog, rows.columns [ c ].type ) != CATALOG_NONE || rows.columns [ c ].type == in.types.position || rows.columns [ c ].type == in.types.parent ) && place.written [ c ] >= of.captured_stamp )
			return true;

	return false;

}

void net::publisher_look ( publisher& of, world::world& in ) {

	sight_walls ( of.sight, in );
	of.sight.bodies.resize ( of.entities.count ( ) );

	for ( int32_t row = 0; row < of.entities.count ( ); row++ ) {

		const published& one = of.entities [ row ];
		sight_body& body = of.sight.bodies [ row ];

		body.used = false;

		if ( !one.alive || of.sight.walls.empty ( ) )
			continue;

		sight_body_read ( body, in, one.local );
		body.net = one.net;
		body.lead = one.owner >= 0 && one.owner < of.viewers.count ( ) ? of.viewers [ one.owner ].lead : 0.0f;
		sight_stand ( of.sight, body );

	}

}

void net::publisher_views ( publisher& of, const world::world& in, int32_t slot ) {

	if ( slot < 0 || slot >= of.viewers.count ( ) || !of.viewers [ slot ].active )
		return;

	viewer& seen = of.viewers [ slot ];

	seen.has_eye = false;
	seen.row = SIGHT_NONE;

	for ( int32_t row = 0; row < of.entities.count ( ); row++ ) {

		const published& one = of.entities [ row ];

		if ( one.alive && !one.part && one.owner == slot && one.placed ) {

			seen.eye [ 0 ] = one.place [ 0 ];
			seen.eye [ 1 ] = one.place [ 1 ];
			seen.eye [ 2 ] = one.place [ 2 ];
			seen.has_eye = true;
			seen.row = row;

			break;

		}

	}

	seen.entities.resize ( of.entities.count ( ) );
	publisher_want ( of, seen );

	for ( int32_t i = of.held.count ( ) - 1; i >= 0; i-- )
		if ( of.entities [ of.held [ i ] ].above >= 0 && of.wanted [ of.held [ i ] ] == 0 && seen.entities [ of.held [ i ] ].spawned )
			publisher_away ( of, seen, of.held [ i ] );

	for ( int32_t row : of.held ) {

		const published& one = of.entities [ row ];
		viewer_entity& known = seen.entities [ row ];
		bool off = parentage_off ( in, one.local, parentage_read ( in, one.local, of.ids ) );

		if ( of.wanted [ row ] == 0 && known.spawned ) {

			publisher_away ( of, seen, row );

		} else if ( of.wanted [ row ] != 0 && !known.spawned ) {

			known = viewer_entity ( );
			known.spawned = true;
			known.off = off;
			known.epoch = of.snapshot;

			outgoing made;
			stock::pack_writer message;

			spawn_write ( in, one.local, one.net, one.owner, of.ids, message );
			message.finish ( );
			made.slot = slot;
			made.bytes = stock::move ( message.bytes );
			of.reliable.push ( stock::move ( made ) );
			seen.spawned++;

		} else if ( known.spawned && known.off != off ) {

			outgoing turned;
			stock::pack_writer message;

			message.u8 ( MESSAGES_TURNED );
			message.varint ( one.net );
			message.u8 ( off ? 0 : 1 );
			turned.slot = slot;
			turned.bytes = stock::move ( message.bytes );
			of.reliable.push ( stock::move ( turned ) );
			known.off = off;

		}

	}

}

void net::publisher_want ( publisher& of, const viewer& seen ) {

	of.wanted.clear ( );
	of.wanted.resize ( of.entities.count ( ) );

	for ( int32_t row : of.held )
		for ( int32_t at = of.entities [ row ].owner == seen.slot ? row : -1; at >= 0 && of.wanted [ at ] == 0; at = of.entities [ at ].above )
			of.wanted [ at ] = 1;

	for ( int32_t row : of.held ) {

		const published& one = of.entities [ row ];
		bool carried = one.above < 0 || of.wanted [ one.above ] != 0;

		if ( of.wanted [ row ] == 0 && carried )
			of.wanted [ row ] = ( one.part && one.above >= 0 ) || publisher_relevant ( of, row, seen, seen.entities [ row ].spawned ) ? 1 : 0;

	}

}

void net::publisher_away ( publisher& of, viewer& seen, int32_t row ) {

	outgoing gone;
	stock::pack_writer message;

	message.u8 ( MESSAGES_DESPAWN );
	message.varint ( of.entities [ row ].net );
	gone.slot = seen.slot;
	gone.bytes = stock::move ( message.bytes );
	of.reliable.push ( stock::move ( gone ) );
	seen.entities [ row ].spawned = false;
	seen.despawned++;

}

bool net::publisher_relevant ( publisher& of, int32_t row, const viewer& seen, bool was ) {

	const published& one = of.entities [ row ];
	double limit = one.distance > 0.0f ? static_cast < double > ( one.distance ) : static_cast < double > ( of.relevance );

	if ( one.owner == seen.slot || !seen.has_eye || !one.placed )
		return true;

	if ( sight_hidden ( of.sight, seen.row, row, of.snapshot ) )
		return false;

	if ( limit <= 0.0 )
		return true;

	if ( was )
		limit *= PUBLISHER_KEEP;

	double dx = one.place [ 0 ] - seen.eye [ 0 ];
	double dy = one.place [ 1 ] - seen.eye [ 1 ];
	double dz = one.place [ 2 ] - seen.eye [ 2 ];

	return dx * dx + dy * dy + dz * dz <= limit * limit;

}

int32_t net::publisher_hidden_by ( const publisher& of, int32_t slot, int32_t row ) {

	const viewer& seen = of.viewers [ slot ];

	if ( !seen.active || seen.row < 0 || seen.row >= of.sight.bodies.count ( ) || row >= of.sight.bodies.count ( ) || row >= seen.entities.count ( ) || seen.entities [ row ].spawned || !of.sight.bodies [ row ].used )
		return SIGHT_NONE;

	const sight_pair* pair = of.sight.pairs.find ( sight_key ( of.sight.bodies [ seen.row ], of.sight.bodies [ row ] ) );

	return pair && pair->wall < of.sight.walls.count ( ) ? pair->wall : SIGHT_NONE;

}

const stock::pack_writer& net::publisher_change ( const net_catalog& catalog, published& one, const published_state* base ) {

	uint32_t from = base ? base->snapshot : 0;

	for ( int32_t i = 0; i < one.changes_made; i++ )
		if ( one.changes [ i ].from == from )
			return one.changes [ i ].made;

	if ( one.changes_made == one.changes.count ( ) )
		one.changes.push ( published_change ( ) );

	published_change& fresh = one.changes [ one.changes_made++ ];

	fresh.from = from;
	fresh.made.clear ( );
	state_encode ( fresh.made, catalog, one.history.back ( ).state, base ? &base->state : nullptr );

	return fresh.made;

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
	out.u8 ( static_cast < uint8_t > ( stock::min ( of.load * MESSAGES_LOAD_ONE, 255.0f ) ) );

	if ( of.catalog.guessing )
		out.u16 ( seen.answers );

	int32_t count_at = out.bytes.count ( );

	out.u16 ( 0 );

	uint32_t facts = halting_write ( of.still, of.flow, server_tick, out );

	of.order.clear ( );

	for ( int32_t row = 0; row < seen.entities.count ( ); row++ ) {

		viewer_entity& known = seen.entities [ row ];
		const published& one = of.entities [ row ];

		if ( !known.spawned || one.history.empty ( ) || ( known.baseline != 0 && one.changed_at <= known.baseline ) )
			continue;

		double weight = static_cast < double > ( one.priority > 0.0f ? one.priority : 0.01f );

		if ( one.owner == slot )
			weight *= PUBLISHER_OWNED_WEIGHT;

		if ( seen.has_eye && one.placed ) {

			double dx = one.place [ 0 ] - seen.eye [ 0 ];
			double dy = one.place [ 1 ] - seen.eye [ 1 ];
			double dz = one.place [ 2 ] - seen.eye [ 2 ];

			weight *= 1.0 + PUBLISHER_NEAR / ( 1.0 + stock::sqrt ( dx * dx + dy * dy + dz * dz ) );

		}

		known.waiting += weight;
		of.order.push ( row );

	}

	stock::sort_stable ( of.order, [ & ] ( int32_t a, int32_t b ) {

		double left = seen.entities [ a ].waiting;
		double right = seen.entities [ b ].waiting;

		return left > right || ( left == right && of.entities [ a ].net < of.entities [ b ].net );

	} );

	snapshot_record& record = seen.records [ of.snapshot % PUBLISHER_RECORDS ];

	record.snapshot = of.snapshot;
	record.used = true;
	record.included.clear ( );

	int32_t misses = 0;

	for ( int32_t row : of.order ) {

		if ( record.included.count ( ) == MESSAGES_INCLUDED_MOST )
			break;

		viewer_entity& known = seen.entities [ row ];
		published& one = of.entities [ row ];
		const published_state* base = known.baseline != 0 && of.snapshot - known.baseline <= PUBLISHER_BASELINE_MOST ? publisher_state_at ( one, known.baseline ) : nullptr;
		uint32_t back = base ? of.snapshot - known.baseline : 0;
		const stock::pack_writer& change = publisher_change ( of.catalog, one, base );

		if ( out.bit_count ( ) + ( stock::pack_varint_size ( one.net ) + stock::pack_varint_size ( back ) ) * 8 + change.bit_count ( ) > budget * 8 ) {

			if ( ++misses >= PUBLISHER_MISSES_MOST )
				break;

			continue;

		}

		out.varint ( one.net );
		out.varint ( back );
		out.add ( change );
		record.included.push ( row );
		known.waiting = 0.0;

	}

	out.finish ( );

	for ( int32_t row : of.order )
		if ( of.entities [ row ].owner == slot && seen.entities [ row ].waiting > 0.0 )
			facts |= MESSAGES_OWN_LEFT;

	if ( record.included.count ( ) == of.order.count ( ) )
		facts |= MESSAGES_TOLD_ALL;

	uint32_t counted = facts << MESSAGES_FACTS_AT | static_cast < uint32_t > ( record.included.count ( ) );

	out.bytes [ count_at ] = static_cast < uint8_t > ( counted );
	out.bytes [ count_at + 1 ] = static_cast < uint8_t > ( counted >> 8 );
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

	for ( int32_t row : record.included ) {

		viewer_entity& known = seen.entities [ row ];

		if ( known.spawned && snapshot >= known.epoch && snapshot > known.baseline )
			known.baseline = snapshot;

	}

	record.used = false;
	record.included.clear ( );

}

const net::published_state* net::publisher_state_at ( const published& one, uint32_t snapshot ) {

	for ( int32_t i = one.history.count ( ) - 1; i >= 0; i-- )
		if ( one.history [ i ].snapshot <= snapshot )
			return &one.history [ i ];

	return nullptr;

}

net::published* net::publisher_find ( publisher& of, uint32_t net ) {

	int32_t* row = of.by_net.find ( net );

	return row && of.entities [ *row ].alive ? &of.entities [ *row ] : nullptr;

}