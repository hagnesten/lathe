#include "world/binary/binary.h"
#include "world/tags/tags.h"
#include "world/events/events.h"
#include "world/keyed/keyed.h"
#include "world/older/older.h"
#include "world/resources/resources.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

void world::binary_put ( stock::list < uint8_t >& out, const void* from, int32_t size ) {

	if ( size > 0 )
		out.add ( static_cast < const uint8_t* > ( from ), size );

}

void world::binary_put_u32 ( stock::list < uint8_t >& out, uint32_t value ) {

	binary_put ( out, &value, 4 );

}

void world::binary_put_u64 ( stock::list < uint8_t >& out, uint64_t value ) {

	binary_put ( out, &value, 8 );

}

void world::binary_put_text ( stock::list < uint8_t >& out, const stock::text& value ) {

	binary_put_u32 ( out, static_cast < uint32_t > ( value.size ( ) ) );
	binary_put ( out, value.get ( ), value.size ( ) );

}

bool world::binary_take ( binary_reader& reader, void* to, int64_t size ) {

	if ( !reader.fine || size < 0 || reader.at + size > reader.size ) {

		reader.fine = false;

		return false;

	}

	stock::bytes_copy ( to, reader.bytes + reader.at, size );
	reader.at += size;

	return true;

}

uint32_t world::binary_take_u32 ( binary_reader& reader ) {

	uint32_t value = 0;

	binary_take ( reader, &value, 4 );

	return value;

}

uint64_t world::binary_take_u64 ( binary_reader& reader ) {

	uint64_t value = 0;

	binary_take ( reader, &value, 8 );

	return value;

}

stock::text world::binary_take_text ( binary_reader& reader ) {

	uint32_t size = binary_take_u32 ( reader );

	if ( size > BINARY_NAME_MOST || reader.at + size > reader.size ) {

		reader.fine = false;

		return stock::text ( );

	}

	stock::text made ( reinterpret_cast < const char* > ( reader.bytes + reader.at ), static_cast < int32_t > ( size ) );

	reader.at += size;

	return made;

}

bool world::binary_write ( const world& from, stock::list < uint8_t >& out ) {

	binary_write_types ( from, out );
	binary_write_state ( from, out, nullptr );

	return true;

}

void world::binary_write_types ( const world& from, stock::list < uint8_t >& out ) {

	out.clear ( );
	binary_put_u32 ( out, BINARY_MAGIC );
	binary_put_u32 ( out, BINARY_VERSION );
	binary_put_u32 ( out, static_cast < uint32_t > ( from.types.types.count ( ) ) );

	for ( const type_record& record : from.types.types ) {

		uint8_t role = static_cast < uint8_t > ( record.role );
		uint8_t clock = static_cast < uint8_t > ( record.clock );

		binary_put_text ( out, record.name );
		binary_put_u64 ( out, record.layout_hash );
		binary_put_u32 ( out, static_cast < uint32_t > ( record.version ) );
		binary_put_u32 ( out, static_cast < uint32_t > ( record.size ) );
		binary_put ( out, &role, 1 );
		binary_put ( out, &clock, 1 );
		binary_put_u32 ( out, static_cast < uint32_t > ( record.fields.count ( ) ) );

		for ( const field_record& field : record.fields ) {

			uint8_t kind = static_cast < uint8_t > ( field.kind );

			binary_put_text ( out, field.name );
			binary_put ( out, &kind, 1 );
			binary_put_u32 ( out, static_cast < uint32_t > ( field.offset ) );
			binary_put_u32 ( out, static_cast < uint32_t > ( field.count ) );
			binary_put_u32 ( out, static_cast < uint32_t > ( field.record ) );

			if ( field.kind != field_kind::BUFFER )
				continue;

			uint8_t item = static_cast < uint8_t > ( field.item );
			uint8_t keyed = field.keyed ? 1 : 0;

			binary_put ( out, &item, 1 );
			binary_put_u32 ( out, static_cast < uint32_t > ( field.item_record ) );
			binary_put ( out, &keyed, 1 );

		}

	}

}

void world::binary_part_end ( const stock::list < uint8_t >& out, stock::list < binary_part >* parts, uint64_t key ) {

	if ( parts )
		parts->push ( { key, out.count ( ) } );

}

void world::binary_write_state ( const world& from, stock::list < uint8_t >& out, stock::list < binary_part >* parts ) {

	binary_put_u64 ( out, from.tick );
	binary_put_u32 ( out, static_cast < uint32_t > ( from.entities.slots.count ( ) ) );

	for ( const entity_slot& slot : from.entities.slots ) {

		uint8_t alive = slot.alive ? 1 : 0;

		binary_put_u32 ( out, slot.generation );
		binary_put ( out, &alive, 1 );

	}

	binary_part_end ( out, parts, BINARY_PART_ENTITIES );
	binary_put_u32 ( out, static_cast < uint32_t > ( from.entities.free.count ( ) ) );

	for ( uint32_t index : from.entities.free )
		binary_put_u32 ( out, index );

	binary_part_end ( out, parts, BINARY_PART_FREE );

	int32_t tables = 0;

	for ( const table& rows : from.tables )
		tables += rows.rows > 0 ? 1 : 0;

	binary_put_u32 ( out, static_cast < uint32_t > ( tables ) );
	binary_part_end ( out, parts, BINARY_PART_TABLES );

	for ( const table& rows : from.tables ) {

		if ( rows.rows == 0 )
			continue;

		uint64_t key = stock::hash_bytes ( rows.types.data ( ), static_cast < int64_t > ( rows.types.count ( ) ) * 4, BINARY_PART_TABLES );

		binary_put_u32 ( out, static_cast < uint32_t > ( rows.types.count ( ) ) );

		for ( int32_t type : rows.types )
			binary_put_u32 ( out, static_cast < uint32_t > ( type ) );

		binary_put_u32 ( out, static_cast < uint32_t > ( rows.rows ) );

		for ( int32_t c = 0; c < rows.chunks.count ( ); c++ )
			binary_put ( out, table_entities ( rows, c ), rows.chunks [ c ].rows * 8 );

		binary_part_end ( out, parts, key );

		for ( const table_column& column : rows.columns ) {

			for ( const table_chunk& chunk : rows.chunks )
				binary_put ( out, chunk.memory + column.offset, column.size * chunk.rows );

			binary_part_end ( out, parts, stock::hash_bytes ( &column.type, 4, key ) );

		}

	}

	binary_put_u32 ( out, static_cast < uint32_t > ( from.data.slots.count ( ) ) );

	for ( const store_slot& slot : from.data.slots ) {

		uint8_t alive = slot.alive ? 1 : 0;

		binary_put ( out, &alive, 1 );
		binary_put_u32 ( out, slot.generation );
		binary_put_u32 ( out, static_cast < uint32_t > ( slot.alive ? slot.size : 0 ) );

		if ( slot.alive )
			binary_put ( out, from.data.pages [ slot.page ].bytes.data ( ) + slot.offset, slot.size );

	}

	binary_part_end ( out, parts, BINARY_PART_STORE );
	binary_put_u32 ( out, static_cast < uint32_t > ( from.data.free_slots.count ( ) ) );

	for ( uint32_t index : from.data.free_slots )
		binary_put_u32 ( out, index );

	binary_part_end ( out, parts, BINARY_PART_STORE_FREE );
	binary_put_u32 ( out, static_cast < uint32_t > ( from.resources.count ( ) - ( resource_find ( from, from.types.cursor ) ? 1 : 0 ) ) );

	for ( const world_resource& resource : from.resources ) {

		if ( resource.type == from.types.cursor )
			continue;

		binary_put_u32 ( out, static_cast < uint32_t > ( resource.type ) );
		binary_put_u32 ( out, static_cast < uint32_t > ( resource.bytes.count ( ) ) );
		binary_put ( out, resource.bytes.data ( ), resource.bytes.count ( ) );

	}

	binary_part_end ( out, parts, BINARY_PART_RESOURCES );
	binary_put_u32 ( out, static_cast < uint32_t > ( from.events.count ( ) ) );

	for ( const event_queue& queue : from.events ) {

		binary_put_u32 ( out, static_cast < uint32_t > ( queue.type ) );
		binary_put_u32 ( out, static_cast < uint32_t > ( queue.now.count ( ) ) );
		binary_put_u32 ( out, static_cast < uint32_t > ( queue.next.count ( ) ) );
		binary_put ( out, queue.now.data ( ), queue.now.count ( ) );
		binary_put ( out, queue.next.data ( ), queue.next.count ( ) );
		binary_put_u32 ( out, static_cast < uint32_t > ( queue.due.count ( ) ) );

		for ( const event_wait& one : queue.due ) {

			binary_put_u64 ( out, static_cast < uint64_t > ( one.due ) );
			binary_put_u32 ( out, one.who.index );
			binary_put_u32 ( out, one.who.generation );

		}

		binary_put ( out, queue.later.data ( ), queue.later.count ( ) );

	}

	binary_part_end ( out, parts, BINARY_PART_EVENTS );

}

bool world::binary_read_types ( binary_reader& reader, uint32_t version, world& into, stock::list < binary_type >& types ) {

	uint32_t count = binary_take_u32 ( reader );

	if ( count > 65536 )
		reader.fine = false;

	for ( uint32_t t = 0; t < count && reader.fine; t++ ) {

		binary_type made;
		uint8_t role = 0;
		uint8_t clock = 0;

		made.name = binary_take_text ( reader );
		made.layout_hash = binary_take_u64 ( reader );
		made.version = version > 2 ? static_cast < int32_t > ( binary_take_u32 ( reader ) ) : 1;

		if ( made.version < 1 )
			reader.fine = false;

		made.size = static_cast < int32_t > ( binary_take_u32 ( reader ) );
		binary_take ( reader, &role, 1 );
		binary_take ( reader, &clock, 1 );
		made.role = static_cast < type_role > ( role );
		made.clock = static_cast < type_clock > ( clock );

		uint32_t fields = binary_take_u32 ( reader );

		if ( fields > 4096 || made.size < 0 || made.size > TYPES_SIZE_MOST || role > static_cast < uint8_t > ( type_role::ROW ) || clock > 1 )
			reader.fine = false;

		for ( uint32_t f = 0; f < fields && reader.fine; f++ ) {

			binary_field field;
			uint8_t kind = 0;

			field.name = binary_take_text ( reader );
			binary_take ( reader, &kind, 1 );
			field.kind = static_cast < field_kind > ( kind );
			field.offset = static_cast < int32_t > ( binary_take_u32 ( reader ) );
			field.count = static_cast < int32_t > ( binary_take_u32 ( reader ) );
			field.record = static_cast < int32_t > ( binary_take_u32 ( reader ) );

			if ( version > 3 && kind == static_cast < uint8_t > ( field_kind::BUFFER ) ) {

				uint8_t item = 0;
				uint8_t keyed = 0;

				binary_take ( reader, &item, 1 );
				field.item = static_cast < field_kind > ( item );
				field.item_record = static_cast < int32_t > ( binary_take_u32 ( reader ) );
				binary_take ( reader, &keyed, 1 );
				field.keyed = keyed != 0;

				bool listed = field.item == field_kind::RECORD;

				if ( item > static_cast < uint8_t > ( field_kind::LABEL ) || ( field.keyed && !listed ) || ( listed && ( field.item_record < 0 || field.item_record >= static_cast < int32_t > ( t ) || types [ field.item_record ].size == 0 ) ) )
					reader.fine = false;
				else if ( listed )
					made.older = made.older || types [ field.item_record ].older;

			}

			bool nested = field.kind == field_kind::RECORD;
			int32_t nested_size = nested && field.record >= 0 && field.record < static_cast < int32_t > ( t ) ? types [ field.record ].size : 0;
			int64_t bytes = static_cast < int64_t > ( nested ? nested_size : field_size ( field.kind ) ) * field.count;

			if ( kind > static_cast < uint8_t > ( field_kind::LABEL ) || field.count < 1 || field.offset < 0 || field.offset + bytes > made.size || ( nested && nested_size == 0 ) )
				reader.fine = false;

			if ( reader.fine ) {

				made.older = made.older || ( nested && types [ field.record ].older );
				made.values += binary_values ( types, field );

			}

			if ( made.values > BINARY_VALUES_MOST )
				reader.fine = false;

			made.fields.push ( field );

		}

		int32_t current = types_known ( into.types, made.name.get ( ) );

		if ( current == TYPES_NONE && made.role == type_role::TAG && reader.fine )
			current = tags_learn ( into.types, made.name );

		const type_record* record = types_at ( into.types, current );

		made.current = record && record->role == made.role ? current : TYPES_NONE;
		made.older = made.older || ( made.current != TYPES_NONE && record->upgrade && made.version < record->version );
		types.push ( stock::move ( made ) );

	}

	return reader.fine;

}

bool world::binary_read ( world& into, const uint8_t* bytes, int64_t size, stock::text& why ) {

	binary_reader reader;
	stock::list < binary_type > types;
	stock::list < binary_list > lists;

	reader.bytes = bytes;
	reader.size = bytes && size > 0 ? size : 0;
	world_replaced ( into );

	auto fail = [ & ] ( const char* what ) {

		for ( table& rows : into.tables )
			table_release ( rows );

		into.entities = entity_table ( );
		into.data = store ( );
		resources_replace ( into, stock::list < world_resource > ( ) );
		into.events.clear ( );
		into.event_index.clear ( );
		why = stock::text ( what );

		return false;

	};

	uint32_t magic = binary_take_u32 ( reader );
	uint32_t version = binary_take_u32 ( reader );

	if ( magic != BINARY_MAGIC || version < 1 || version > BINARY_VERSION )
		return fail ( "not a Lathe world, or another version" );

	if ( !binary_read_types ( reader, version, into, types ) )
		return fail ( "the type table is damaged" );

	for ( table& rows : into.tables )
		table_release ( rows );

	into.entities = entity_table ( );
	into.data = store ( );
	resources_replace ( into, stock::list < world_resource > ( ) );
	into.events.clear ( );
	into.event_index.clear ( );
	into.tick = binary_take_u64 ( reader );

	uint32_t slots = binary_take_u32 ( reader );

	if ( slots > 0x10000000u || !reader.fine )
		return fail ( "the entity table is damaged" );

	for ( uint32_t i = 0; i < slots && reader.fine; i++ ) {

		entity_slot slot;
		uint8_t alive = 0;

		slot.generation = binary_take_u32 ( reader );
		binary_take ( reader, &alive, 1 );
		slot.alive = alive != 0;
		into.entities.slots.push ( slot );
		into.entities.alive += slot.alive ? 1 : 0;

	}

	uint32_t freed = binary_take_u32 ( reader );

	for ( uint32_t i = 0; i < freed && reader.fine; i++ ) {

		uint32_t index = binary_take_u32 ( reader );

		if ( index >= slots || into.entities.slots [ static_cast < int32_t > ( index ) ].alive )
			return fail ( "the free list names a live or missing entity" );

		into.entities.free.push ( index );

	}

	uint32_t tables = binary_take_u32 ( reader );

	for ( uint32_t t = 0; t < tables && reader.fine; t++ ) {

		uint32_t count = binary_take_u32 ( reader );
		stock::list < int32_t > file_types;
		stock::list < int32_t > wanted;

		if ( count > WORLD_TYPES_MOST )
			return fail ( "a table holds too many types" );

		for ( uint32_t i = 0; i < count && reader.fine; i++ ) {

			uint32_t type = binary_take_u32 ( reader );

			if ( type >= static_cast < uint32_t > ( types.count ( ) ) )
				return fail ( "a table names a type the file does not have" );

			file_types.push ( static_cast < int32_t > ( type ) );

			if ( types [ static_cast < int32_t > ( type ) ].current != TYPES_NONE && !wanted.has ( types [ static_cast < int32_t > ( type ) ].current ) )
				wanted.push ( types [ static_cast < int32_t > ( type ) ].current );

		}

		for ( int32_t i = 1; i < wanted.count ( ); i++ )
			for ( int32_t j = i; j > 0 && wanted [ j - 1 ] > wanted [ j ]; j-- )
				stock::swap ( wanted [ j - 1 ], wanted [ j ] );

		uint32_t rows = binary_take_u32 ( reader );
		int32_t target = world_table_for ( into, wanted.data ( ), wanted.count ( ) );

		if ( target < 0 || rows > 0x10000000u || reader.at + static_cast < int64_t > ( rows ) * 8 > reader.size )
			return fail ( "a table is damaged" );

		stock::list < entity > ids;
		stock::list < int32_t > chunks;
		stock::list < int32_t > places;

		for ( uint32_t r = 0; r < rows && reader.fine; r++ ) {

			entity one;

			binary_take ( reader, &one, 8 );

			entity_slot* slot = entities_slot ( into.entities, one );

			if ( !slot || slot->table != ENTITIES_NOWHERE )
				return fail ( "a row names an entity that is not alive or is placed twice" );

			int32_t chunk = 0;
			int32_t row = 0;

			if ( !table_push ( into.types, into.tables [ target ], one, into.tick, chunk, row ) )
				return fail ( "a row could not be placed" );

			slot->table = target;
			slot->chunk = chunk;
			slot->row = row;
			ids.push ( one );
			chunks.push ( chunk );
			places.push ( row );

		}

		for ( int32_t file_type : file_types ) {

			const binary_type& from = types [ file_type ];
			int64_t block = static_cast < int64_t > ( from.size ) * rows;

			if ( !reader.fine || reader.at + block > reader.size )
				return fail ( "a table's data is cut short" );

			const uint8_t* cells = reader.bytes + reader.at;

			reader.at += block;

			if ( from.current == TYPES_NONE || from.size == 0 )
				continue;

			table& placed = into.tables [ target ];
			int32_t column = table_column_of ( placed, from.current );

			for ( int32_t r = 0; r < static_cast < int32_t > ( rows ); r++ ) {

				uint8_t* cell = table_cell ( placed, chunks [ r ], places [ r ], column );

				binary_carry ( into, types, file_type, cells + static_cast < int64_t > ( r ) * from.size, cell, lists );

			}

		}

	}

	for ( int32_t i = 0; i < into.entities.slots.count ( ) && reader.fine; i++ ) {

		entity_slot& slot = into.entities.slots [ i ];

		if ( !slot.alive || slot.table != ENTITIES_NOWHERE )
			continue;

		int32_t empty = world_table_for ( into, nullptr, 0 );
		int32_t chunk = 0;
		int32_t row = 0;

		table_push ( into.types, into.tables [ empty ], entity { static_cast < uint32_t > ( i ), slot.generation }, into.tick, chunk, row );
		into.entities.slots [ i ].table = empty;
		into.entities.slots [ i ].chunk = chunk;
		into.entities.slots [ i ].row = row;

	}

	uint32_t store_slots = binary_take_u32 ( reader );

	if ( store_slots > 0x10000000u )
		return fail ( "the store is damaged" );

	for ( uint32_t i = 0; i < store_slots && reader.fine; i++ ) {

		uint8_t alive = 0;
		store_slot slot;

		binary_take ( reader, &alive, 1 );
		slot.generation = binary_take_u32 ( reader );

		uint32_t length = binary_take_u32 ( reader );

		if ( !reader.fine || ( alive && reader.at + length > reader.size ) || slot.generation == 0 )
			return fail ( "the store is damaged" );

		if ( alive ) {

			int32_t which = store_class ( static_cast < int32_t > ( length ) );
			int32_t room = which >= 0 ? store_class_room ( which ) : static_cast < int32_t > ( length );
			store_block block;

			store_place ( into.data, room, block );
			slot.page = block.page;
			slot.offset = block.offset;
			slot.size = static_cast < int32_t > ( length );
			slot.room = room;
			slot.alive = true;
			stock::bytes_copy ( into.data.pages [ block.page ].bytes.data ( ) + block.offset, reader.bytes + reader.at, length );
			reader.at += length;
			into.data.alive++;

		}

		into.data.slots.push ( slot );

	}

	uint32_t store_free = binary_take_u32 ( reader );

	for ( uint32_t i = 0; i < store_free && reader.fine; i++ ) {

		uint32_t index = binary_take_u32 ( reader );

		if ( index >= store_slots || into.data.slots [ static_cast < int32_t > ( index ) ].alive )
			return fail ( "the store's free list is damaged" );

		into.data.free_slots.push ( index );

	}

	uint32_t resources = binary_take_u32 ( reader );

	for ( uint32_t i = 0; i < resources && reader.fine; i++ ) {

		uint32_t type = binary_take_u32 ( reader );
		uint32_t length = binary_take_u32 ( reader );

		if ( type >= static_cast < uint32_t > ( types.count ( ) ) || reader.at + length > reader.size || length != static_cast < uint32_t > ( types [ static_cast < int32_t > ( type ) ].size ) )
			return fail ( "a resource is damaged" );

		const binary_type& from = types [ static_cast < int32_t > ( type ) ];
		const uint8_t* old = reader.bytes + reader.at;

		reader.at += length;

		if ( from.current == TYPES_NONE || from.current == into.types.cursor )
			continue;

		world_resource made;
		const type_record& record = into.types.types [ from.current ];

		made.type = from.current;
		made.bytes = record.defaults;
		made.written = into.tick;

		binary_carry ( into, types, static_cast < int32_t > ( type ), old, made.bytes.data ( ), lists );

		into.resources.push ( stock::move ( made ) );
		into.resource_index.set ( from.current, into.resources.count ( ) - 1 );

	}

	if ( version > 1 && reader.fine && !binary_read_events ( reader, version, into, types, lists ) )
		return fail ( "the events are damaged" );

	if ( !reader.fine )
		return fail ( "the file is cut short" );

	if ( reader.at != reader.size )
		return fail ( "more follows the world" );

	for ( const binary_list& one : lists )
		if ( !binary_convert_items ( into, types, one ) )
			return fail ( "a list grows too large in its new layout" );

	return true;

}

bool world::binary_read_events ( binary_reader& reader, uint32_t version, world& into, const stock::list < binary_type >& types, stock::list < binary_list >& lists ) {

	uint32_t queues = binary_take_u32 ( reader );

	for ( uint32_t q = 0; q < queues && reader.fine; q++ ) {

		uint32_t type = binary_take_u32 ( reader );
		uint32_t sizes [ 3 ] = { binary_take_u32 ( reader ), binary_take_u32 ( reader ), 0 };

		if ( type >= static_cast < uint32_t > ( types.count ( ) ) || sizes [ 0 ] > BINARY_EVENTS_MOST || sizes [ 1 ] > BINARY_EVENTS_MOST )
			return false;

		const binary_type& from = types [ static_cast < int32_t > ( type ) ];
		uint32_t each = static_cast < uint32_t > ( from.size );
		event_queue* queue = from.current != TYPES_NONE ? events_queue ( into, from.current ) : nullptr;

		for ( int32_t part = 0; part < ( version > 4 ? 3 : 2 ); part++ ) {

			if ( part == 2 && !binary_read_waits ( reader, each, queue, sizes [ part ] ) )
				return false;

			if ( each == 0 || sizes [ part ] % each != 0 || reader.at + sizes [ part ] > reader.size )
				return false;

			const uint8_t* old = reader.bytes + reader.at;

			reader.at += sizes [ part ];

			if ( !queue )
				continue;

			const type_record& record = into.types.types [ from.current ];
			stock::list < uint8_t >& events = part == 0 ? queue->now : part == 1 ? queue->next : queue->later;
			int32_t count = static_cast < int32_t > ( sizes [ part ] / each );

			events.resize ( count * record.size );

			for ( int32_t i = 0; i < count; i++ )
				binary_carry ( into, types, static_cast < int32_t > ( type ), old + static_cast < int64_t > ( i ) * from.size, events.data ( ) + static_cast < int64_t > ( i ) * record.size, lists );

		}

	}

	return reader.fine;

}

bool world::binary_read_waits ( binary_reader& reader, uint32_t each, event_queue* queue, uint32_t& size ) {

	uint32_t count = binary_take_u32 ( reader );

	if ( !reader.fine || each == 0 || count > BINARY_EVENTS_MOST / each || reader.at + static_cast < int64_t > ( count ) * 16 > reader.size )
		return false;

	size = count * each;

	for ( uint32_t i = 0; i < count; i++ ) {

		event_wait one;

		one.due = static_cast < int64_t > ( binary_take_u64 ( reader ) );
		one.who.index = binary_take_u32 ( reader );
		one.who.generation = binary_take_u32 ( reader );

		if ( queue )
			queue->due.push ( one );

	}

	return reader.fine;

}

bool world::binary_numeric ( field_kind kind ) {

	switch ( kind ) {

		case field_kind::BOOLEAN:
		case field_kind::INT8:
		case field_kind::INT16:
		case field_kind::INT32:
		case field_kind::INT64:
		case field_kind::UINT8:
		case field_kind::UINT16:
		case field_kind::UINT32:
		case field_kind::UINT64:
		case field_kind::FLOAT32:
		case field_kind::FLOAT64:
		case field_kind::ENUM:
			return true;

		default:
			return false;

	}

}

double world::binary_number ( const uint8_t* at, field_kind kind ) {

	switch ( kind ) {

		case field_kind::BOOLEAN: return at [ 0 ] ? 1.0 : 0.0;
		case field_kind::INT8: return static_cast < int8_t > ( at [ 0 ] );
		case field_kind::UINT8: return at [ 0 ];

		case field_kind::INT16: {

			int16_t value = 0;

			stock::bytes_copy ( &value, at, 2 );

			return value;

		}

		case field_kind::UINT16: {

			uint16_t value = 0;

			stock::bytes_copy ( &value, at, 2 );

			return value;

		}

		case field_kind::INT32:
		case field_kind::ENUM: {

			int32_t value = 0;

			stock::bytes_copy ( &value, at, 4 );

			return value;

		}

		case field_kind::UINT32: {

			uint32_t value = 0;

			stock::bytes_copy ( &value, at, 4 );

			return value;

		}

		case field_kind::INT64: {

			int64_t value = 0;

			stock::bytes_copy ( &value, at, 8 );

			return static_cast < double > ( value );

		}

		case field_kind::UINT64: {

			uint64_t value = 0;

			stock::bytes_copy ( &value, at, 8 );

			return static_cast < double > ( value );

		}

		case field_kind::FLOAT32: {

			float value = 0.0f;

			stock::bytes_copy ( &value, at, 4 );

			return value;

		}

		case field_kind::FLOAT64: {

			double value = 0.0;

			stock::bytes_copy ( &value, at, 8 );

			return value;

		}

		default:
			return 0.0;

	}

}

void world::binary_put_number ( uint8_t* at, field_kind kind, double value ) {

	double whole = stock::round ( stock::is_nan ( value ) ? 0.0 : value );

	switch ( kind ) {

		case field_kind::BOOLEAN: at [ 0 ] = value != 0.0 ? 1 : 0; break;
		case field_kind::INT8: at [ 0 ] = static_cast < uint8_t > ( static_cast < int8_t > ( stock::clamp ( whole, -128.0, 127.0 ) ) ); break;
		case field_kind::UINT8: at [ 0 ] = static_cast < uint8_t > ( stock::clamp ( whole, 0.0, 255.0 ) ); break;

		case field_kind::INT16: {

			int16_t made = static_cast < int16_t > ( stock::clamp ( whole, -32768.0, 32767.0 ) );

			stock::bytes_copy ( at, &made, 2 );

			break;

		}

		case field_kind::UINT16: {

			uint16_t made = static_cast < uint16_t > ( stock::clamp ( whole, 0.0, 65535.0 ) );

			stock::bytes_copy ( at, &made, 2 );

			break;

		}

		case field_kind::INT32:
		case field_kind::ENUM: {

			int32_t made = stock::to_int32 ( whole );

			stock::bytes_copy ( at, &made, 4 );

			break;

		}

		case field_kind::UINT32: {

			uint32_t made = stock::to_uint32 ( whole );

			stock::bytes_copy ( at, &made, 4 );

			break;

		}

		case field_kind::INT64: {

			int64_t made = stock::to_int64 ( whole );

			stock::bytes_copy ( at, &made, 8 );

			break;

		}

		case field_kind::UINT64: {

			uint64_t made = stock::to_uint64 ( whole );

			stock::bytes_copy ( at, &made, 8 );

			break;

		}

		case field_kind::FLOAT32: {

			float made = static_cast < float > ( value );

			stock::bytes_copy ( at, &made, 4 );

			break;

		}

		case field_kind::FLOAT64:

			stock::bytes_copy ( at, &value, 8 );

			break;

		default:
			break;

	}

}

void world::binary_carry ( const world& in, const stock::list < binary_type >& file_types, int32_t file_type, const uint8_t* old, uint8_t* out, stock::list < binary_list >& lists ) {

	const binary_type& from = file_types [ file_type ];
	const type_record& to = in.types.types [ from.current ];

	if ( from.layout_hash == to.layout_hash && from.size == to.size && !from.older )
		stock::bytes_copy ( out, old, from.size );
	else
		binary_convert ( in, file_types, file_type, old, from.current, out, lists );

}

double world::binary_ask ( const void* self, const char* field, int32_t index, bool* has ) {

	const binary_older& from = *static_cast < const binary_older* > ( self );
	double value = 0.0;
	bool found = false;

	for ( const binary_field& one : ( *from.types ) [ from.type ].fields )
		if ( one.name == field && index >= 0 && index < binary_values ( *from.types, one ) )
			found = binary_value ( from, one, index, value );

	if ( has )
		*has = found;

	return value;

}

int64_t world::binary_values ( const stock::list < binary_type >& types, const binary_field& field ) {

	if ( field.kind == field_kind::LABEL )
		return 0;

	return field.kind == field_kind::RECORD ? field.count * types [ field.record ].values : field.count;

}

bool world::binary_value ( const binary_older& from, const binary_field& field, int64_t index, double& out ) {

	const binary_field* at = &field;
	const uint8_t* bytes = from.bytes + field.offset;

	while ( at->kind == field_kind::RECORD ) {

		const binary_type& inner = ( *from.types ) [ at->record ];
		const binary_field* next = nullptr;

		if ( inner.values == 0 )
			return false;

		bytes += index / inner.values * inner.size;
		index %= inner.values;

		for ( int32_t i = 0; !next && i < inner.fields.count ( ); i++ ) {

			int64_t held = binary_values ( *from.types, inner.fields [ i ] );

			if ( index < held )
				next = &inner.fields [ i ];
			else
				index -= held;

		}

		if ( !next )
			return false;

		bytes += next->offset;
		at = next;

	}

	if ( !binary_numeric ( at->kind ) )
		return false;

	out = binary_number ( bytes + index * field_size ( at->kind ), at->kind );

	return true;

}

void world::binary_convert ( const world& in, const stock::list < binary_type >& file_types, int32_t file_type, const uint8_t* old, int32_t to_type, uint8_t* out, stock::list < binary_list >& lists ) {

	const binary_type& from = file_types [ file_type ];
	const type_record& to = in.types.types [ to_type ];

	stock::bytes_copy ( out, to.defaults.data ( ), to.size );

	for ( const field_record& field : to.fields ) {

		const binary_field* match = nullptr;

		for ( const binary_field& candidate : from.fields )
			if ( candidate.name == field.name || ( !field.was.empty ( ) && candidate.name == field.was ) )
				match = &candidate;

		if ( match )
			binary_convert_field ( in, file_types, *match, old, field, out, lists );

	}

	binary_older given { &file_types, file_type, old };

	older_mend ( to, from.version, binary_ask, &given, out );

}

void world::binary_convert_field ( const world& in, const stock::list < binary_type >& file_types, const binary_field& from, const uint8_t* old, const field_record& to, uint8_t* out, stock::list < binary_list >& lists ) {

	int32_t count = stock::min ( to.count, from.count );
	bool listed = to.kind == field_kind::BUFFER && from.kind == field_kind::BUFFER && binary_items_changed ( in, file_types, from, to );

	for ( int32_t i = 0; i < count; i++ ) {

		if ( to.kind == field_kind::RECORD && from.kind == field_kind::RECORD ) {

			const type_record* nested = types_at ( in.types, to.record );

			if ( !nested || from.record < 0 || from.record >= file_types.count ( ) )
				continue;

			binary_convert ( in, file_types, from.record, old + from.offset + i * file_types [ from.record ].size, to.record, out + to.offset + i * nested->size, lists );

		} else if ( to.kind == from.kind && to.kind != field_kind::RECORD ) {

			int32_t size = field_size ( to.kind );

			stock::bytes_copy ( out + to.offset + i * size, old + from.offset + i * size, size );

			if ( listed ) {

				binary_list one { store_handle ( ), &from, &to };

				stock::bytes_copy ( &one.handle, old + from.offset + i * size, size );
				lists.push ( one );

			}

		} else if ( binary_numeric ( to.kind ) && binary_numeric ( from.kind ) ) {

			binary_put_number ( out + to.offset + i * field_size ( to.kind ), to.kind, binary_number ( old + from.offset + i * field_size ( from.kind ), from.kind ) );

		}

	}

}

bool world::binary_items_changed ( const world& in, const stock::list < binary_type >& file_types, const binary_field& from, const field_record& to ) {

	if ( from.item == field_kind::BUFFER || !field_lists ( to ) )
		return false;

	if ( from.item != to.item || from.keyed != to.keyed )
		return true;

	if ( from.item != field_kind::RECORD )
		return false;

	const binary_type& old = file_types [ from.item_record ];
	const type_record* record = types_at ( in.types, to.item_record );

	return !record || old.older || old.size != record->size || old.layout_hash != record->layout_hash;

}

bool world::binary_convert_items ( world& in, const stock::list < binary_type >& file_types, const binary_list& one ) {

	const uint8_t* bytes = store_bytes ( in.data, one.handle );
	int32_t old_size = one.from->item == field_kind::RECORD ? file_types [ one.from->item_record ].size : field_size ( one.from->item );
	int32_t size = field_item_size ( in.types, *one.to );
	int32_t count = bytes && old_size > 0 ? store_size ( in.data, one.handle ) / old_size : 0;
	bool related = one.from->keyed == one.to->keyed && ( one.from->item == one.to->item || ( binary_numeric ( one.from->item ) && binary_numeric ( one.to->item ) ) );

	if ( !bytes )
		return true;

	if ( !related || size <= 0 || count == 0 )
		return store_resize ( in.data, one.handle, 0 );

	if ( static_cast < int64_t > ( count ) * size > BINARY_VALUES_MOST )
		return false;

	stock::list < uint8_t > made;
	stock::list < binary_list > none;
	binary_field from;
	field_record to = field_items ( in.types, *one.to, count * size );
	store_handle handle = one.handle;
	int32_t kept = count * size;

	from.kind = one.from->item;
	from.record = one.from->item_record;
	from.count = count;
	made.fill ( kept, 0 );
	binary_convert_field ( in, file_types, from, bytes, to, made.data ( ), none );

	if ( !keyed_sort ( in.types, *one.to, made.data ( ), kept ) ) {

		field_kind key = in.types.types [ one.to->item_record ].fields [ 0 ].kind;

		kept = size;

		for ( int32_t at = size; at < made.count ( ); at += size ) {

			if ( !keyed_before ( key, made.data ( ) + kept - size, made.data ( ) + at ) )
				continue;

			if ( kept != at )
				stock::bytes_copy ( made.data ( ) + kept, made.data ( ) + at, size );

			kept += size;

		}

	}

	return store_put ( in.data, handle, made.data ( ), kept );

}