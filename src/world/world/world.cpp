#include "world/world/world.h"
#include "world/rosters/rosters.h"
#include "world/patterns/patterns.h"
#include "world/events/events.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"

constinit stock::atomic < uint64_t > world::world_editions;

world::world::~world ( ) {

	world_release ( *this );
	rosters_drop ( *this );

}

void world::world_replaced ( world& into ) {

	into.edition = world_editions.add ( 1 );
	stamps_touch_all ( into.stamps );

}

void world::world_start ( world& into ) {

	world_release ( into );
	into.types = type_registry ( );
	into.entities = entity_table ( );
	into.tick = 1;
	into.telling = false;
	world_replaced ( into );
	types_builtin ( into.types );
	stamps_reset ( into.stamps );
	world_table_for ( into, nullptr, 0 );

}

void world::world_release ( world& of ) {

	if ( of.patterns )
		stock::destroy ( of.patterns );

	of.patterns = nullptr;

	for ( scene_ready& one : of.scenes_ready )
		stock::destroy ( one.library );

	of.scenes_ready.clear ( );

	for ( world_companion& one : of.companions )
		one.release ( one.state );

	for ( table& one : of.tables )
		table_release ( one );

	of.companions.clear ( );
	of.tables.clear ( );
	of.signatures.clear ( );
	of.resources.clear ( );
	of.resource_index.clear ( );
	of.events.clear ( );
	of.event_index.clear ( );
	of.data = store ( );
	of.roster_places.clear ( );
	of.leftovers = leftover_store ( );

}

void world::world_looks_take ( world& into, const stock::list < look >& from ) {

	for ( int32_t i = 0; i < into.looks.count ( ); i++ ) {

		look& mine = into.looks [ i ];
		const look* theirs = i < from.count ( ) && from [ i ].key == mine.key ? &from [ i ] : nullptr;

		for ( int32_t f = 0; f < from.count ( ) && !theirs; f++ )
			if ( from [ f ].key == mine.key )
				theirs = &from [ f ];

		mine.tick = theirs ? theirs->tick : 0;

	}

}

int32_t world::world_table_for ( world& into, const int32_t* types, int32_t count ) {

	uint64_t signature = table_signature ( types, count );
	const int32_t* found = into.signatures.find ( signature );

	auto same = [ & ] ( const table& known ) {

		bool equal = known.types.count ( ) == count;

		for ( int32_t i = 0; i < count && equal; i++ )
			equal = known.types [ i ] == types [ i ];

		return equal;

	};

	if ( found ) {

		if ( same ( into.tables [ *found ] ) )
			return *found;

		for ( int32_t i = 0; i < into.tables.count ( ); i++ )
			if ( same ( into.tables [ i ] ) )
				return i;

	}

	table made;

	if ( !table_make ( into.types, types, count, made ) )
		return -1;

	into.tables.push ( stock::move ( made ) );

	int32_t index = into.tables.count ( ) - 1;

	if ( !found )
		into.signatures.set ( signature, index );

	return index;

}

void world::world_tables_cut ( world& of, int32_t count ) {

	while ( of.tables.count ( ) > count ) {

		table& last = of.tables.back ( );
		uint64_t signature = table_signature ( last.types.data ( ), last.types.count ( ) );
		const int32_t* known = of.signatures.find ( signature );

		if ( known && *known == of.tables.count ( ) - 1 )
			of.signatures.remove ( signature );

		table_release ( last );
		of.tables.pop ( );

	}

}

world::entity world::world_create ( world& into ) {

	return world_create_with ( into, nullptr, 0 );

}

world::entity world::world_create_with ( world& into, const int32_t* types, int32_t count ) {

	if ( count < 0 || count > WORLD_TYPES_MOST )
		return entity ( );

	int32_t sorted [ WORLD_TYPES_MOST ] = { };

	for ( int32_t i = 0; i < count; i++ )
		sorted [ i ] = types [ i ];

	for ( int32_t i = 1; i < count; i++ )
		for ( int32_t j = i; j > 0 && sorted [ j - 1 ] > sorted [ j ]; j-- )
			stock::swap ( sorted [ j - 1 ], sorted [ j ] );

	int32_t unique = 0;

	for ( int32_t i = 0; i < count; i++ )
		if ( unique == 0 || sorted [ unique - 1 ] != sorted [ i ] )
			sorted [ unique++ ] = sorted [ i ];

	int32_t index = world_table_for ( into, sorted, unique );

	if ( index < 0 )
		return entity ( );

	entity made = entities_create ( into.entities );
	entity_slot* slot = entities_slot ( into.entities, made );
	int32_t chunk = 0;
	int32_t row = 0;

	if ( !table_push ( into.types, into.tables [ index ], made, into.tick, chunk, row ) ) {

		entities_destroy ( into.entities, made );

		return entity ( );

	}

	world_touch_chunk ( into, into.tables [ index ], chunk );
	slot->table = index;
	slot->chunk = chunk;
	slot->row = row;

	for ( int32_t i = 0; i < unique; i++ )
		events_gained ( into, made, sorted [ i ] );

	if ( world_has ( into, made, into.types.switched_off ) )
		hierarchy_rest ( into, made );

	return made;

}

bool world::world_destroy ( world& from, entity which ) {

	entity_slot* slot = entities_slot ( from.entities, which );

	if ( !slot )
		return false;

	table& rows = from.tables [ slot->table ];

	for ( int32_t c = 0; c < rows.columns.count ( ); c++ ) {

		uint8_t* cell = rows.columns [ c ].size > 0 ? table_cell ( rows, slot->chunk, slot->row, c ) : nullptr;

		if ( cell )
			world_release_handles ( from, rows.columns [ c ].type, cell );

		events_lost ( from, which, rows.columns [ c ].type, cell );

	}

	world_touch_chunk ( from, rows, slot->chunk );

	entity moved = table_remove ( rows, from.tick, slot->chunk, slot->row );

	if ( moved.valid ( ) ) {

		entity_slot* other = entities_slot ( from.entities, moved );

		other->row = slot->row;

	}

	if ( !from.leftovers.sets.empty ( ) )
		from.leftovers.sets.remove ( leftovers_key ( which ) );

	return entities_destroy ( from.entities, which );

}

bool world::world_move ( world& in, entity which, int32_t table_index ) {

	entity_slot* slot = entities_slot ( in.entities, which );

	if ( !slot || table_index < 0 || table_index >= in.tables.count ( ) )
		return false;

	if ( slot->table == table_index )
		return true;

	table& before = in.tables [ slot->table ];
	table& after = in.tables [ table_index ];
	int32_t chunk = 0;
	int32_t row = 0;

	if ( !table_push ( in.types, after, which, in.tick, chunk, row ) )
		return false;

	for ( int32_t c = 0; c < after.columns.count ( ); c++ ) {

		int32_t old = table_column_of ( before, after.columns [ c ].type );

		if ( old != TABLE_NO_COLUMN && after.columns [ c ].size > 0 )
			stock::bytes_copy ( table_cell ( after, chunk, row, c ), table_cell ( before, slot->chunk, slot->row, old ), after.columns [ c ].size );

	}

	world_touch_chunk ( in, after, chunk );
	world_touch_chunk ( in, before, slot->chunk );

	entity moved = table_remove ( before, in.tick, slot->chunk, slot->row );

	if ( moved.valid ( ) )
		entities_slot ( in.entities, moved )->row = slot->row;

	slot->table = table_index;
	slot->chunk = chunk;
	slot->row = row;

	return true;

}

uint8_t* world::world_add ( world& in, entity which, int32_t type ) {

	entity_slot* slot = entities_slot ( in.entities, which );

	if ( !slot || !types_at ( in.types, type ) )
		return nullptr;

	table& now = in.tables [ slot->table ];

	if ( table_column_of ( now, type ) == TABLE_NO_COLUMN ) {

		int32_t count = now.types.count ( );

		if ( count >= WORLD_TYPES_MOST )
			return nullptr;

		int32_t wanted [ WORLD_TYPES_MOST ] = { };
		int32_t used = 0;
		bool placed = false;

		for ( int32_t i = 0; i < count; i++ ) {

			if ( !placed && type < now.types [ i ] ) {

				wanted [ used++ ] = type;
				placed = true;

			}

			wanted [ used++ ] = now.types [ i ];

		}

		if ( !placed )
			wanted [ used++ ] = type;

		int32_t target = world_table_for ( in, wanted, used );

		if ( target < 0 || !world_move ( in, which, target ) )
			return nullptr;

		events_gained ( in, which, type );

		if ( type == in.types.switched_off )
			hierarchy_rest ( in, which );

	}

	return world_write ( in, which, type );

}

bool world::world_remove ( world& in, entity which, int32_t type ) {

	entity_slot* slot = entities_slot ( in.entities, which );

	if ( !slot )
		return false;

	table& now = in.tables [ slot->table ];
	int32_t column = table_column_of ( now, type );

	if ( column == TABLE_NO_COLUMN )
		return false;

	uint8_t* cell = now.columns [ column ].size > 0 ? table_cell ( now, slot->chunk, slot->row, column ) : nullptr;

	if ( cell )
		world_release_handles ( in, type, cell );

	events_lost ( in, which, type, cell );

	int32_t wanted [ WORLD_TYPES_MOST ] = { };
	int32_t used = 0;

	for ( int32_t one : now.types )
		if ( one != type )
			wanted [ used++ ] = one;

	int32_t target = world_table_for ( in, wanted, used );

	if ( target < 0 || !world_move ( in, which, target ) )
		return false;

	if ( type == in.types.switched_off )
		hierarchy_rest ( in, which );

	return true;

}

bool world::world_has ( const world& in, entity which, int32_t type ) {

	const entity_slot* slot = entities_slot ( in.entities, which );

	return slot && table_column_of ( in.tables [ slot->table ], type ) != TABLE_NO_COLUMN;

}

bool world::world_rests ( const world& in, const table& rows ) {

	return table_column_of ( rows, in.types.resting ) != TABLE_NO_COLUMN;

}

const uint8_t* world::world_read ( const world& in, entity which, int32_t type ) {

	const entity_slot* slot = entities_slot ( in.entities, which );

	if ( !slot )
		return nullptr;

	const table& at = in.tables [ slot->table ];
	int32_t column = table_column_of ( at, type );

	if ( column == TABLE_NO_COLUMN || at.columns [ column ].size == 0 )
		return nullptr;

	return table_cell ( at, slot->chunk, slot->row, column );

}

uint8_t* world::world_write ( world& in, entity which, int32_t type ) {

	entity_slot* slot = entities_slot ( in.entities, which );

	if ( !slot )
		return nullptr;

	table& at = in.tables [ slot->table ];
	int32_t column = table_column_of ( at, type );

	if ( column == TABLE_NO_COLUMN || at.columns [ column ].size == 0 )
		return nullptr;

	table_mark ( at.chunks [ slot->chunk ], column, in.tick );
	at.chunks [ slot->chunk ].touched [ column ] = stamps_touch ( in.stamps, type );

	return table_cell ( at, slot->chunk, slot->row, column );

}

int32_t world::world_count ( const world& in ) {

	return in.entities.alive;

}

bool world::world_shown ( const world& in, entity one ) {

	return ( in.types.unseen < 0 || !world_has ( in, one, in.types.unseen ) ) && ( !in.shown || in.shown ( in.shown_given, in, one ) );

}

void world::world_touch_chunk ( world& in, table& rows, int32_t chunk ) {

	for ( int32_t c = 0; c < rows.columns.count ( ); c++ )
		rows.chunks [ chunk ].touched [ c ] = stamps_touch ( in.stamps, rows.columns [ c ].type );

}

void* world::world_companion_of ( world& in, companion_make make, companion_release release ) {

	stock::spin_hold hold ( in.stamps.guard );

	for ( const world_companion& one : in.companions )
		if ( one.release == release )
			return one.state;

	in.companions.push ( world_companion { make ( ), release } );

	return in.companions.back ( ).state;

}

void world::world_release_handles ( world& in, int32_t type, uint8_t* cell ) {

	const type_record* record = types_at ( in.types, type );

	if ( !record || !record->holds_handles || !cell )
		return;

	for ( const field_record& field : record->fields )
		world_release_field ( in, field, cell );

}

void world::world_release_field ( world& in, const field_record& field, uint8_t* cell ) {

	for ( int32_t i = 0; i < field.count; i++ ) {

		if ( field.kind == field_kind::TEXT || field.kind == field_kind::BUFFER ) {

			store_handle handle;

			stock::bytes_copy ( &handle, cell + field.offset + i * 8, 8 );
			store_free ( in.data, handle );
			stock::bytes_zero ( cell + field.offset + i * 8, 8 );

		} else if ( field.kind == field_kind::RECORD ) {

			const type_record* nested = types_at ( in.types, field.record );

			if ( nested )
				world_release_handles ( in, field.record, cell + field.offset + i * nested->size );

		}

	}

}