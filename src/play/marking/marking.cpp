#include "play/marking/marking.h"
#include "play/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"

uint32_t play::marking_number ( const world::world& in, world::entity one ) {

	lathe::mark_3d mark;

	return world::cells_read ( in, one, in.types.mark_3d, mark ) ? stock::min ( mark.number, static_cast < uint32_t > ( MESH_MARKS_MOST ) ) : 0u;

}

void play::marking_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.mark_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			graphics::mesh_item item;
			world::entity one = chunk.ids [ r ];

			if ( !world::world_has ( in, one, in.types.liquid_3d ) && !world::world_has ( in, one, in.types.finish_3d ) && drawing_solid_read ( in, one, origin, sees, item ) )
				out.push ( item );

		}

	}

}