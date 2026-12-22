#include "world/links/transforms/transforms.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/queries/queries.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/vectors/vectors.h"

bool world::transforms_placed ( const world& in, entity which ) {

	return world_has ( in, which, in.types.position ) || world_has ( in, which, in.types.position_2d );

}

bool world::transforms_touched ( const world& in, const table& rows, const table_chunk& chunk, uint64_t since ) {

	const int32_t types [ 7 ] = { in.types.position, in.types.rotation, in.types.scale, in.types.position_2d, in.types.rotation_2d, in.types.scale_2d, in.types.parent };

	for ( int32_t type : types ) {

		int32_t column = table_column_of ( rows, type );

		if ( column != TABLE_NO_COLUMN && chunk.written [ column ] >= since )
			return true;

	}

	return false;

}

bool world::transforms_any_touched ( const world& in, uint64_t since ) {

	for ( const table& rows : in.tables ) {

		if ( rows.moved >= since )
			return true;

		for ( const table_chunk& chunk : rows.chunks )
			if ( transforms_touched ( in, rows, chunk, since ) )
				return true;

	}

	return false;

}

world::placed_transform world::transforms_local ( const world& in, entity which, const stock::list < moved_transform >* moved ) {

	placed_transform made;
	const entity_slot* slot = entities_slot ( in.entities, which );
	const uint8_t* cell = nullptr;

	if ( !slot )
		return made;

	const table& rows = in.tables [ slot->table ];

	auto read = [ & ] ( int32_t type ) -> const uint8_t* {

		int32_t column = table_column_of ( rows, type );

		return column != TABLE_NO_COLUMN ? table_cell ( rows, slot->chunk, slot->row, column ) : nullptr;

	};

	if ( ( cell = read ( in.types.position ) ) )
		stock::bytes_copy ( &made.position, cell, 24 );

	if ( ( cell = read ( in.types.rotation ) ) )
		stock::bytes_copy ( &made.rotation, cell, 16 );

	for ( int32_t i = 0; moved && i < moved->count ( ); i++ ) {

		const moved_transform& one = ( *moved ) [ i ];

		if ( one.one != which )
			continue;

		made.position = one.position;

		if ( one.turned )
			made.rotation = one.rotation;

	}

	if ( ( cell = read ( in.types.scale ) ) )
		stock::bytes_copy ( &made.scale, cell, 12 );

	if ( ( cell = read ( in.types.position_2d ) ) )
		stock::bytes_copy ( &made.position, cell, 16 );

	if ( ( cell = read ( in.types.rotation_2d ) ) ) {

		float angle = 0.0f;

		stock::bytes_copy ( &angle, cell, 4 );
		made.rotation = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, angle );

	}

	if ( ( cell = read ( in.types.scale_2d ) ) )
		stock::bytes_copy ( &made.scale, cell, 8 );

	return made;

}

world::placed_transform world::transforms_combine ( const placed_transform& parent, const placed_transform& local ) {

	placed_transform made;
	stock::vector3 offset = stock::rotate ( parent.rotation, stock::rough ( local.position ) * parent.scale );

	made.position = stock::offset ( parent.position, offset );
	made.rotation = stock::normalize ( parent.rotation * local.rotation );
	made.scale = parent.scale * local.scale;

	return made;

}

int32_t world::transforms_update ( world& in ) {

	stock::list < entity > placed;
	int32_t kinds [ 2 ] = { in.types.position, in.types.position_2d };

	for ( int32_t kind : kinds ) {

		query all;
		query_walk walk;
		query_chunk chunk;

		query_add ( all, kind, query_access::READ );

		while ( query_next ( in, all, walk, chunk ) )
			for ( int32_t r = 0; r < chunk.count; r++ )
				placed.push ( chunk.ids [ r ] );

	}

	for ( entity one : placed )
		if ( !world_has ( in, one, in.types.world_transform ) )
			world_add ( in, one, in.types.world_transform );

	stock::list < entity > walk;
	stock::list < placed_transform > parents;
	int32_t written = 0;

	for ( entity root : placed ) {

		entity above = hierarchy_parent ( in, root );
		bool held = false;

		for ( int32_t steps = 0; above.valid ( ) && !held && steps <= in.entities.slots.count ( ); steps++ ) {

			held = transforms_placed ( in, above );
			above = hierarchy_parent ( in, above );

		}

		if ( held )
			continue;

		walk.clear ( );
		parents.clear ( );
		walk.push ( root );
		parents.push ( placed_transform ( ) );

		while ( !walk.empty ( ) ) {

			entity at = walk.back ( );
			placed_transform from = parents.back ( );

			walk.pop ( );
			parents.pop ( );

			placed_transform mine = transforms_combine ( from, transforms_local ( in, at ) );
			uint8_t* cell = world_write ( in, at, in.types.world_transform );

			if ( cell ) {

				stock::bytes_copy ( cell, &mine, sizeof ( placed_transform ) );
				written++;

			}

			const entity* children = nullptr;
			int32_t count = hierarchy_children ( in, at, children );

			for ( int32_t i = count - 1; i >= 0; i-- ) {

				if ( !entities_alive ( in.entities, children [ i ] ) || hierarchy_parent ( in, children [ i ] ) != at )
					continue;

				walk.push ( children [ i ] );
				parents.push ( mine );

			}

		}

	}

	return written;

}

world::placed_transform world::transforms_world ( const world& in, entity which, const stock::list < moved_transform >* moved ) {

	entity chain [ TRANSFORMS_DEPTH ];
	int32_t count = 0;

	for ( entity at = which; at.valid ( ) && count < TRANSFORMS_DEPTH; at = hierarchy_parent ( in, at ) )
		chain [ count++ ] = at;

	placed_transform placed = count > 0 ? transforms_local ( in, chain [ count - 1 ], moved ) : placed_transform ( );

	placed.rotation = stock::normalize ( placed.rotation );

	for ( int32_t i = count - 2; i >= 0; i-- )
		placed = transforms_combine ( placed, transforms_local ( in, chain [ i ], moved ) );

	return placed;

}

world::placed_transform world::transforms_read ( const world& in, entity which ) {

	placed_transform made;
	const uint8_t* cell = world_read ( in, which, in.types.world_transform );

	if ( cell )
		stock::bytes_copy ( &made, cell, sizeof ( placed_transform ) );

	return made;

}