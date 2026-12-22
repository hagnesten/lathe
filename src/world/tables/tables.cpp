#include "world/tables/tables.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"

constinit stock::atomic < uint64_t > world::table_serial;

uint64_t world::table_signature ( const int32_t* types, int32_t count ) {

	return stock::hash_bytes ( types, static_cast < int64_t > ( count ) * 4, 0x7461626C65ull );

}

bool world::table_layout ( const type_registry& registry, table& out, int32_t capacity ) {

	int64_t at = static_cast < int64_t > ( sizeof ( entity ) ) * capacity;

	out.columns.clear ( );

	for ( int32_t type : out.types ) {

		const type_record* record = types_at ( registry, type );
		table_column column;
		int64_t align = record ? record->align : 1;

		at = ( at + align - 1 ) & ~( align - 1 );
		column.type = type;
		column.offset = static_cast < int32_t > ( at );
		column.size = record ? record->size : 0;
		out.columns.push ( column );
		at += static_cast < int64_t > ( column.size ) * capacity;

	}

	out.capacity = capacity;
	out.chunk_bytes = static_cast < int32_t > ( ( at + 63 ) & ~63ll );

	return at <= TABLE_CHUNK_BYTES;

}

bool world::table_make ( const type_registry& registry, const int32_t* types, int32_t count, table& out ) {

	out = table ( );

	for ( int32_t i = 0; i < count; i++ ) {

		if ( !types_at ( registry, types [ i ] ) || ( i > 0 && types [ i ] <= types [ i - 1 ] ) )
			return false;

		out.types.push ( types [ i ] );

	}

	out.signature = table_signature ( types, count );

	int64_t row_bytes = static_cast < int64_t > ( sizeof ( entity ) );

	for ( int32_t i = 0; i < count; i++ )
		row_bytes += types_at ( registry, types [ i ] )->size;

	int32_t capacity = static_cast < int32_t > ( TABLE_CHUNK_BYTES / row_bytes );

	while ( capacity > 1 && !table_layout ( registry, out, capacity ) )
		capacity--;

	if ( capacity < 1 )
		capacity = 1;

	if ( !table_layout ( registry, out, capacity ) && capacity > 1 )
		return false;

	out.chunk_bytes = stock::max ( out.chunk_bytes, capacity == 1 ? out.chunk_bytes : TABLE_CHUNK_BYTES );

	return true;

}

int32_t world::table_column_of ( const table& of, int32_t type ) {

	int32_t low = 0;
	int32_t high = of.types.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;

		if ( of.types [ middle ] == type )
			return middle;

		if ( of.types [ middle ] < type )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return TABLE_NO_COLUMN;

}

int32_t world::table_chunk_make ( table& into, uint64_t tick ) {

	table_chunk made;

	made.block = stock::allocate ( into.chunk_bytes + 64, stock::memory_tag::WORLD );

	if ( !made.block )
		return -1;

	made.memory = reinterpret_cast < uint8_t* > ( ( reinterpret_cast < uintptr_t > ( made.block ) + 63 ) & ~static_cast < uintptr_t > ( 63 ) );
	made.serial = table_serial.add ( 1 );
	made.written.fill ( into.columns.count ( ), tick );
	made.edits.fill ( into.columns.count ( ), 0u );
	made.touched.fill ( into.columns.count ( ), 0 );
	into.chunks.push ( stock::move ( made ) );

	return into.chunks.count ( ) - 1;

}

void world::table_mark ( table_chunk& place, int32_t column, uint64_t tick ) {

	place.written [ column ] = tick;
	place.edits [ column ]++;

}

bool world::table_push ( const type_registry& registry, table& into, entity which, uint64_t tick, int32_t& chunk, int32_t& row ) {

	chunk = -1;

	for ( int32_t i = 0; i < into.chunks.count ( ); i++ ) {

		if ( into.chunks [ i ].rows < into.capacity ) {

			chunk = i;

			break;

		}

	}

	if ( chunk < 0 )
		chunk = table_chunk_make ( into, tick );

	if ( chunk < 0 )
		return false;

	table_chunk& place = into.chunks [ chunk ];

	row = place.rows;
	table_entities ( into, chunk ) [ row ] = which;

	for ( int32_t c = 0; c < into.columns.count ( ); c++ ) {

		const table_column& column = into.columns [ c ];

		if ( column.size == 0 )
			continue;

		const type_record* record = types_at ( registry, column.type );

		stock::bytes_copy ( place.memory + column.offset + static_cast < int64_t > ( column.size ) * row, record->defaults.data ( ), column.size );
		table_mark ( place, c, tick );

	}

	place.rows++;
	into.rows++;
	into.moved = tick;

	return true;

}

world::entity world::table_remove ( table& from, uint64_t tick, int32_t chunk, int32_t row ) {

	table_chunk& place = from.chunks [ chunk ];
	int32_t last = place.rows - 1;
	entity moved;

	if ( row != last ) {

		entity* ids = table_entities ( from, chunk );

		ids [ row ] = ids [ last ];
		moved = ids [ row ];

		for ( const table_column& column : from.columns )
			if ( column.size > 0 )
				stock::bytes_copy ( place.memory + column.offset + static_cast < int64_t > ( column.size ) * row, place.memory + column.offset + static_cast < int64_t > ( column.size ) * last, column.size );

	}

	for ( uint32_t& edits : place.edits )
		edits++;

	place.rows--;
	from.rows--;
	from.moved = tick;

	while ( !from.chunks.empty ( ) && from.chunks.back ( ).rows == 0 ) {

		stock::release ( from.chunks.back ( ).block );
		from.chunks.pop ( );

	}

	return moved;

}

uint8_t* world::table_cell ( table& of, int32_t chunk, int32_t row, int32_t column ) {

	const table_column& at = of.columns [ column ];

	return of.chunks [ chunk ].memory + at.offset + static_cast < int64_t > ( at.size ) * row;

}

const uint8_t* world::table_cell ( const table& of, int32_t chunk, int32_t row, int32_t column ) {

	const table_column& at = of.columns [ column ];

	return of.chunks [ chunk ].memory + at.offset + static_cast < int64_t > ( at.size ) * row;

}

world::entity* world::table_entities ( table& of, int32_t chunk ) {

	return reinterpret_cast < entity* > ( of.chunks [ chunk ].memory );

}

const world::entity* world::table_entities ( const table& of, int32_t chunk ) {

	return reinterpret_cast < const entity* > ( of.chunks [ chunk ].memory );

}

void world::table_release ( table& of ) {

	for ( table_chunk& chunk : of.chunks )
		stock::release ( chunk.block );

	of.chunks.clear ( );
	of.rows = 0;

}