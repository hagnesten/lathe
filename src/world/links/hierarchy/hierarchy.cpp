#include "world/links/hierarchy/hierarchy.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/containers/list/list.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/containers/table/table.h"

world::entity world::world_link ( const world& in, entity stored ) {

	return entities_alive ( in.entities, stored ) ? stored : entity ( );

}

world::entity world::hierarchy_parent ( const world& in, entity child ) {

	const uint8_t* cell = world_read ( in, child, in.types.parent );

	if ( !cell )
		return entity ( );

	parent_link link;

	stock::bytes_copy ( &link, cell, sizeof ( parent_link ) );

	return world_link ( in, link.of );

}

int32_t world::hierarchy_order ( const world& in, entity child ) {

	const uint8_t* cell = world_read ( in, child, in.types.parent );

	if ( !cell )
		return 0;

	parent_link link;

	stock::bytes_copy ( &link, cell, sizeof ( parent_link ) );

	return link.order;

}

bool world::hierarchy_descends ( const world& in, entity from, entity ancestor ) {

	entity at = from;

	for ( int32_t steps = 0; at.valid ( ) && steps < in.entities.slots.count ( ) + 1; steps++ ) {

		if ( at == ancestor )
			return true;

		at = hierarchy_parent ( in, at );

	}

	return false;

}

bool world::hierarchy_unlist ( world& in, entity parent, entity child ) {

	uint8_t* cell = world_write ( in, parent, in.types.children );

	if ( !cell )
		return false;

	store_handle handle;

	stock::bytes_copy ( &handle, cell, 8 );

	uint8_t* bytes = store_bytes ( in.data, handle );
	int32_t count = store_size ( in.data, handle ) / 8;

	for ( int32_t i = 0; i < count; i++ ) {

		entity listed;

		stock::bytes_copy ( &listed, bytes + i * 8, 8 );

		if ( listed != child )
			continue;

		stock::bytes_move ( bytes + i * 8, bytes + ( i + 1 ) * 8, static_cast < int64_t > ( count - i - 1 ) * 8 );
		store_resize ( in.data, handle, ( count - 1 ) * 8 );

		return true;

	}

	return false;

}

bool world::hierarchy_list ( world& in, entity parent, entity child, int32_t order ) {

	uint8_t* cell = world_has ( in, parent, in.types.children ) ? world_write ( in, parent, in.types.children ) : world_add ( in, parent, in.types.children );

	if ( !cell )
		return false;

	store_handle handle;

	stock::bytes_copy ( &handle, cell, 8 );

	if ( !store_slot_of ( in.data, handle ) ) {

		handle = store_make ( in.data, 0 );
		cell = world_write ( in, parent, in.types.children );
		stock::bytes_copy ( cell, &handle, 8 );

	}

	int32_t count = store_size ( in.data, handle ) / 8;

	if ( !store_resize ( in.data, handle, ( count + 1 ) * 8 ) )
		return false;

	uint8_t* bytes = store_bytes ( in.data, handle );
	int32_t at = count;

	for ( int32_t i = 0; i < count; i++ ) {

		entity listed;

		stock::bytes_copy ( &listed, bytes + i * 8, 8 );

		int32_t listed_order = hierarchy_order ( in, listed );

		if ( order < listed_order || ( order == listed_order && child.index < listed.index ) ) {

			at = i;

			break;

		}

	}

	stock::bytes_move ( bytes + ( at + 1 ) * 8, bytes + at * 8, static_cast < int64_t > ( count - at ) * 8 );
	stock::bytes_copy ( bytes + at * 8, &child, 8 );
	hierarchy_rest ( in, child );

	return true;

}

void world::hierarchy_gather ( world& in, const stock::list < entity >& children ) {

	stock::table < uint64_t, int32_t > known;
	stock::list < entity > parents;
	stock::list < stock::list < entity > > listed;
	stock::group < uint64_t > joining;

	for ( entity child : children ) {

		entity parent = hierarchy_parent ( in, child );

		if ( !parent.valid ( ) || !joining.add ( static_cast < uint64_t > ( child.index ) << 32 | child.generation ) )
			continue;

		uint64_t key = static_cast < uint64_t > ( parent.index ) << 32 | parent.generation;

		if ( !known.has ( key ) ) {

			known.set ( key, parents.count ( ) );
			parents.push ( parent );
			listed.push ( stock::list < entity > ( ) );

		}

		listed [ *known.find ( key ) ].push ( child );

	}

	for ( int32_t i = 0; i < parents.count ( ); i++ ) {

		const entity* before = nullptr;
		int32_t count = hierarchy_children ( in, parents [ i ], before );

		for ( int32_t at = 0; at < count; at++ )
			if ( entities_alive ( in.entities, before [ at ] ) && !joining.has ( static_cast < uint64_t > ( before [ at ].index ) << 32 | before [ at ].generation ) )
				listed [ i ].push ( before [ at ] );

		stock::sort_stable ( listed [ i ], [ & ] ( entity a, entity b ) {

			int32_t first = hierarchy_order ( in, a );
			int32_t second = hierarchy_order ( in, b );

			return first != second ? first < second : a.index < b.index;

		} );

		uint8_t* cell = world_has ( in, parents [ i ], in.types.children ) ? world_write ( in, parents [ i ], in.types.children ) : world_add ( in, parents [ i ], in.types.children );
		store_handle handle;

		if ( !cell )
			continue;

		stock::bytes_copy ( &handle, cell, 8 );
		store_put ( in.data, handle, reinterpret_cast < const uint8_t* > ( listed [ i ].data ( ) ), listed [ i ].count ( ) * 8 );
		stock::bytes_copy ( cell, &handle, 8 );

	}

	for ( entity child : children )
		if ( hierarchy_parent ( in, child ).valid ( ) )
			hierarchy_rest ( in, child );

}

bool world::hierarchy_set_parent ( world& in, entity child, entity parent, int32_t order ) {

	if ( !entities_alive ( in.entities, child ) || ( parent.valid ( ) && ( !entities_alive ( in.entities, parent ) || hierarchy_descends ( in, parent, child ) ) ) )
		return false;

	entity old = hierarchy_parent ( in, child );

	if ( old.valid ( ) )
		hierarchy_unlist ( in, old, child );

	if ( !parent.valid ( ) ) {

		world_remove ( in, child, in.types.parent );
		hierarchy_rest ( in, child );

		return true;

	}

	uint8_t* cell = world_has ( in, child, in.types.parent ) ? world_write ( in, child, in.types.parent ) : world_add ( in, child, in.types.parent );
	parent_link link;

	link.of = parent;
	link.order = order;
	stock::bytes_copy ( cell, &link, sizeof ( parent_link ) );

	return hierarchy_list ( in, parent, child, order );

}

void world::hierarchy_rest ( world& in, entity root ) {

	stock::list < entity > waiting;

	waiting.push ( root );

	for ( int32_t at = 0; at < waiting.count ( ); at++ ) {

		entity one = waiting [ at ];

		if ( !entities_alive ( in.entities, one ) )
			continue;

		entity above = hierarchy_parent ( in, one );
		bool rests = world_has ( in, one, in.types.switched_off ) || ( above.valid ( ) && world_has ( in, above, in.types.resting ) );

		if ( rests == world_has ( in, one, in.types.resting ) )
			continue;

		if ( rests )
			world_add ( in, one, in.types.resting );
		else
			world_remove ( in, one, in.types.resting );

		const entity* children = nullptr;
		int32_t count = hierarchy_children ( in, one, children );

		waiting.add ( children, count );

	}

}

int32_t world::hierarchy_children ( const world& in, entity parent, const entity*& out ) {

	out = nullptr;

	const uint8_t* cell = world_read ( in, parent, in.types.children );

	if ( !cell )
		return 0;

	store_handle handle;

	stock::bytes_copy ( &handle, cell, 8 );
	out = reinterpret_cast < const entity* > ( store_bytes ( in.data, handle ) );

	return out ? store_size ( in.data, handle ) / 8 : 0;

}

bool world::hierarchy_destroy ( world& in, entity which ) {

	entity parent = hierarchy_parent ( in, which );

	if ( parent.valid ( ) )
		hierarchy_unlist ( in, parent, which );

	return world_destroy ( in, which );

}

int32_t world::hierarchy_destroy_tree ( world& in, entity root ) {

	if ( !entities_alive ( in.entities, root ) )
		return 0;

	if ( !world_has ( in, root, in.types.children ) && !world_has ( in, root, in.types.parent ) )
		return world_destroy ( in, root ) ? 1 : 0;

	stock::list < entity > found;

	found.push ( root );

	for ( int32_t at = 0; at < found.count ( ); at++ ) {

		const entity* children = nullptr;
		int32_t count = hierarchy_children ( in, found [ at ], children );

		for ( int32_t i = 0; i < count; i++ )
			if ( entities_alive ( in.entities, children [ i ] ) )
				found.push ( children [ i ] );

	}

	entity parent = hierarchy_parent ( in, root );

	if ( parent.valid ( ) )
		hierarchy_unlist ( in, parent, root );

	for ( int32_t i = found.count ( ) - 1; i >= 0; i-- )
		world_destroy ( in, found [ i ] );

	return found.count ( );

}