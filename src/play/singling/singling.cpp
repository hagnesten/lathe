#include "play/singling/singling.h"
#include "play/handing/handing.h"
#include "play/drawing/drawing.h"
#include "world/queries/queries.h"

void play::singling_kinds ( const world::world& in, int32_t* kinds ) {

	kinds [ 0 ] = in.types.liquid_3d;
	kinds [ 1 ] = in.types.pixel_3d;
	kinds [ 2 ] = in.types.finish_3d;
	kinds [ 3 ] = in.types.mark_3d;
	kinds [ 4 ] = in.types.values_3d;
	kinds [ 5 ] = in.types.baked_3d;

}

bool play::singling_apart ( const world::world& in, const world::table& rows ) {

	int32_t kinds [ SINGLING_KINDS ];

	singling_kinds ( in, kinds );

	for ( int32_t kind : kinds )
		if ( world::table_column_of ( rows, kind ) != TABLE_NO_COLUMN )
			return true;

	return false;

}

void play::singling_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out ) {

	int32_t kinds [ SINGLING_KINDS ];

	singling_kinds ( in, kinds );

	for ( int32_t k = SINGLING_OWN; k < SINGLING_KINDS; k++ ) {

		world::query_walk walk;
		world::query_chunk chunk;

		while ( world::query_each ( in, kinds [ k ], walk, chunk ) ) {

			bool taken = handing_apart ( in, in.tables [ chunk.table_index ] );

			for ( int32_t before = 0; before < k; before++ )
				taken = taken || world::table_column_of ( in.tables [ chunk.table_index ], kinds [ before ] ) != TABLE_NO_COLUMN;

			for ( int32_t r = 0; !taken && r < chunk.count; r++ ) {

				graphics::mesh_item item;

				if ( drawing_solid_read ( in, chunk.ids [ r ], origin, sees, item ) )
					out.push ( item );

			}

		}

	}

}