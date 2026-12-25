#include "world/snapshots/snapshots.h"
#include "world/resources/resources.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"

void world::snapshot_take ( const world& from, snapshot& out ) {

	out.tick = from.tick;
	out.entities = from.entities;
	out.tables.clear ( );
	out.resources = from.resources;
	out.events = from.events;
	out.data = from.data;
	out.looks = from.looks;

	for ( const table& rows : from.tables ) {

		snapshot_table copy;

		copy.types = rows.types;

		for ( const table_chunk& chunk : rows.chunks ) {

			snapshot_chunk kept;

			kept.rows = chunk.rows;
			kept.bytes.add ( chunk.memory, rows.chunk_bytes );
			kept.written = chunk.written;
			copy.chunks.push ( stock::move ( kept ) );

		}

		out.tables.push ( stock::move ( copy ) );

	}

}

int64_t world::snapshot_bytes ( const snapshot& of ) {

	int64_t total = 0;

	for ( const store_page& page : of.data.pages )
		total += page.bytes.count ( );

	for ( const snapshot_table& rows : of.tables )
		for ( const snapshot_chunk& chunk : rows.chunks )
			total += chunk.bytes.count ( );

	return total;

}

bool world::snapshot_restore ( world& into, const snapshot& from ) {

	stock::list < int32_t > where;

	for ( const snapshot_table& rows : from.tables ) {

		int32_t index = world_table_for ( into, rows.types.data ( ), rows.types.count ( ) );

		if ( index < 0 )
			return false;

		where.push ( index );

	}

	for ( int32_t i = 0; i < from.tables.count ( ); i++ )
		for ( const snapshot_chunk& chunk : from.tables [ i ].chunks )
			if ( chunk.bytes.count ( ) != into.tables [ where [ i ] ].chunk_bytes )
				return false;

	int32_t kept = where.count ( );

	for ( int32_t i = 0; i < where.count ( ); i++ )
		if ( where [ i ] != i )
			kept = into.tables.count ( );

	for ( table& rows : into.tables )
		table_release ( rows );

	world_tables_cut ( into, kept );
	world_replaced ( into );

	for ( int32_t i = 0; i < from.tables.count ( ); i++ ) {

		table& rows = into.tables [ where [ i ] ];

		for ( const snapshot_chunk& chunk : from.tables [ i ].chunks ) {

			int32_t made = table_chunk_make ( rows, from.tick );

			if ( made < 0 )
				return false;

			table_chunk& place = rows.chunks [ made ];

			stock::bytes_copy ( place.memory, chunk.bytes.data ( ), rows.chunk_bytes );
			place.rows = chunk.rows;
			place.written = chunk.written;
			rows.rows += chunk.rows;

		}

	}

	into.entities = from.entities;

	for ( entity_slot& slot : into.entities.slots )
		if ( slot.alive && slot.table >= 0 && slot.table < where.count ( ) )
			slot.table = where [ slot.table ];

	resources_replace ( into, from.resources );
	into.events = from.events;
	into.event_index.clear ( );

	for ( int32_t i = 0; i < into.events.count ( ); i++ )
		into.event_index.set ( into.events [ i ].type, i );

	into.data = from.data;
	into.tick = from.tick;
	world_looks_take ( into, from.looks );

	return true;

}

uint64_t world::snapshot_hash ( const world& of ) {

	uint64_t hash = stock::hash_of ( static_cast < uint64_t > ( of.entities.slots.count ( ) ) );

	for ( const entity_slot& slot : of.entities.slots ) {

		uint64_t facts = ( static_cast < uint64_t > ( slot.generation ) << 1 ) | ( slot.alive ? 1u : 0u );

		hash = stock::hash_bytes ( &facts, 8, hash );

	}

	hash = stock::hash_bytes ( of.entities.free.data ( ), static_cast < int64_t > ( of.entities.free.count ( ) ) * 4, hash );

	for ( const table& rows : of.tables ) {

		if ( rows.rows == 0 )
			continue;

		hash = stock::hash_bytes ( rows.types.data ( ), static_cast < int64_t > ( rows.types.count ( ) ) * 4, hash );

		for ( int32_t c = 0; c < rows.chunks.count ( ); c++ ) {

			const table_chunk& chunk = rows.chunks [ c ];

			hash = stock::hash_bytes ( &chunk.rows, 4, hash );
			hash = stock::hash_bytes ( table_entities ( rows, c ), static_cast < int64_t > ( chunk.rows ) * 8, hash );

			for ( int32_t column = 0; column < rows.columns.count ( ); column++ )
				hash = snapshot_hash_rows ( of, rows, c, column, hash );

		}

	}

	for ( const world_resource& resource : of.resources ) {

		const type_record* record = types_at ( of.types, resource.type );

		if ( !record || record->clock != type_clock::TICK )
			continue;

		for ( const type_range& range : record->ranges )
			hash = stock::hash_bytes ( resource.bytes.data ( ) + range.from, range.size, hash );

	}

	for ( const event_queue& queue : of.events ) {

		const type_record* record = types_at ( of.types, queue.type );

		if ( !record )
			continue;

		hash = snapshot_hash_cells ( *record, queue.now.data ( ), queue.now.count ( ) / queue.size, hash );
		hash = snapshot_hash_cells ( *record, queue.next.data ( ), queue.next.count ( ) / queue.size, hash );

		if ( queue.due.empty ( ) )
			continue;

		hash = snapshot_hash_cells ( *record, queue.later.data ( ), queue.due.count ( ), hash );

		for ( const event_wait& one : queue.due ) {

			const uint64_t facts [ 2 ] = { static_cast < uint64_t > ( one.due ), entity_bits ( one.who ) };

			hash = stock::hash_bytes ( facts, sizeof ( facts ), hash );

		}

	}

	for ( const store_slot& slot : of.data.slots ) {

		uint64_t facts = ( static_cast < uint64_t > ( slot.generation ) << 33 ) | ( static_cast < uint64_t > ( static_cast < uint32_t > ( slot.size ) ) << 1 ) | ( slot.alive ? 1u : 0u );

		hash = stock::hash_bytes ( &facts, 8, hash );

		if ( slot.alive )
			hash = stock::hash_bytes ( of.data.pages [ slot.page ].bytes.data ( ) + slot.offset, slot.size, hash );

	}

	hash = stock::hash_bytes ( of.data.free_slots.data ( ), static_cast < int64_t > ( of.data.free_slots.count ( ) ) * 4, hash );

	return hash;

}

uint64_t world::snapshot_hash_rows ( const world& of, const table& rows, int32_t chunk, int32_t column, uint64_t hash ) {

	const table_column& at = rows.columns [ column ];
	const type_record* record = types_at ( of.types, at.type );
	int32_t count = rows.chunks [ chunk ].rows;

	if ( !record || at.size == 0 || record->clock != type_clock::TICK || count == 0 )
		return hash;

	return snapshot_hash_cells ( *record, rows.chunks [ chunk ].memory + at.offset, count, hash );

}

uint64_t world::snapshot_hash_cells ( const type_record& record, const uint8_t* cells, int32_t count, uint64_t hash ) {

	if ( record.ranges.count ( ) == 1 && record.ranges [ 0 ].from == 0 && record.ranges [ 0 ].size == record.size )
		return stock::hash_bytes ( cells, static_cast < int64_t > ( record.size ) * count, hash );

	stock::list < uint8_t > packed;

	for ( int32_t i = 0; i < count; i++ )
		for ( const type_range& range : record.ranges )
			packed.add ( cells + static_cast < int64_t > ( i ) * record.size + range.from, range.size );

	return stock::hash_bytes ( packed.data ( ), packed.count ( ), hash );

}

bool world::snapshot_same_cell ( const type_record& record, const uint8_t* a, const uint8_t* b ) {

	for ( const type_range& range : record.ranges )
		for ( int32_t i = 0; i < range.size; i++ )
			if ( a [ range.from + i ] != b [ range.from + i ] )
				return false;

	return true;

}

void world::snapshot_compare ( const world& in, const snapshot& before, const snapshot& after, snapshot_diff& out ) {

	out.entries.clear ( );
	out.entities_changed = before.entities.slots.count ( ) != after.entities.slots.count ( ) || before.entities.free.count ( ) != after.entities.free.count ( );

	for ( int32_t i = 0; i < before.entities.slots.count ( ) && !out.entities_changed; i++ ) {

		const entity_slot& a = before.entities.slots [ i ];
		const entity_slot& b = after.entities.slots [ i ];

		out.entities_changed = a.alive != b.alive || a.generation != b.generation || a.table != b.table || a.chunk != b.chunk || a.row != b.row;

	}

	out.resources_changed = before.resources.count ( ) != after.resources.count ( );

	for ( int32_t i = 0; i < before.resources.count ( ) && !out.resources_changed; i++ )
		out.resources_changed = before.resources [ i ].type != after.resources [ i ].type || !stock::bytes_equal ( before.resources [ i ].bytes.data ( ), after.resources [ i ].bytes.data ( ), before.resources [ i ].bytes.count ( ) );

	int32_t tables = stock::min ( stock::min ( before.tables.count ( ), after.tables.count ( ) ), in.tables.count ( ) );

	for ( int32_t t = 0; t < tables; t++ ) {

		const table& layout = in.tables [ t ];
		const snapshot_table& a = before.tables [ t ];
		const snapshot_table& b = after.tables [ t ];
		int32_t chunks = stock::max ( a.chunks.count ( ), b.chunks.count ( ) );

		for ( int32_t c = 0; c < chunks; c++ ) {

			int32_t rows_a = c < a.chunks.count ( ) ? a.chunks [ c ].rows : 0;
			int32_t rows_b = c < b.chunks.count ( ) ? b.chunks [ c ].rows : 0;
			int32_t rows = stock::max ( rows_a, rows_b );

			for ( int32_t column = -1; column < layout.columns.count ( ); column++ ) {

				const type_record* record = column >= 0 ? types_at ( in.types, layout.columns [ column ].type ) : nullptr;

				if ( column >= 0 && ( !record || layout.columns [ column ].size == 0 ) )
					continue;

				diff_entry entry;

				entry.table = t;
				entry.chunk = c;
				entry.column = column;

				for ( int32_t r = 0; r < rows; r++ ) {

					if ( r >= rows_a || r >= rows_b ) {

						entry.rows.push ( r );

						continue;

					}

					int32_t offset = column < 0 ? r * 8 : layout.columns [ column ].offset + r * layout.columns [ column ].size;
					const uint8_t* x = a.chunks [ c ].bytes.data ( ) + offset;
					const uint8_t* y = b.chunks [ c ].bytes.data ( ) + offset;
					bool same = column < 0 ? stock::bytes_equal ( x, y, 8 ) : snapshot_same_cell ( *record, x, y );

					if ( !same )
						entry.rows.push ( r );

				}

				if ( !entry.rows.empty ( ) )
					out.entries.push ( stock::move ( entry ) );

			}

		}

	}

}

void world::ring_start ( snapshot_ring& ring, int32_t capacity ) {

	ring.slots.clear ( );
	ring.slots.resize ( stock::max ( 1, capacity ) );
	ring.capacity = stock::max ( 1, capacity );
	ring.next = 0;
	ring.held = 0;

}

void world::ring_push ( snapshot_ring& ring, const world& from ) {

	if ( ring.capacity == 0 )
		ring_start ( ring, 1 );

	snapshot_take ( from, ring.slots [ ring.next ] );
	ring.next = ( ring.next + 1 ) % ring.capacity;
	ring.held = stock::min ( ring.held + 1, ring.capacity );

}

const world::snapshot* world::ring_back ( const snapshot_ring& ring, int32_t ticks ) {

	if ( ticks < 0 || ticks >= ring.held )
		return nullptr;

	int32_t at = ( ring.next - 1 - ticks + ring.capacity * 2 ) % ring.capacity;

	return &ring.slots [ at ];

}