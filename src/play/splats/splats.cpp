#include "play/splats/splats.h"
#include "play/drawing/drawing.h"
#include "play/framing/framing.h"
#include "sdk/lathe/lathe.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"

void play::splats_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::splat_item >& out ) {

	if ( in.types.splats_3d < 0 )
		return;

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.splats_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];

			if ( !framing_shown ( in, one, sees ) )
				continue;

			lathe::splats_3d splats;
			graphics::splat_item made;
			graphics::mesh_item placed;

			world::cells_read ( in, one, in.types.splats_3d, splats );
			made.file = stock::name ( world::cells_text ( in, splats.file ) );

			if ( made.file.empty ( ) )
				continue;

			drawing_item_place ( in, one, origin, placed );
			stock::bytes_copy ( made.model, placed.model, 64 );
			stock::bytes_copy ( made.color, &splats.color.x, 16 );
			made.size = splats.size;
			made.dot = splats.dot;
			made.bright = splats.brightness;
			made.bands = splats.bands;
			out.push ( made );

		}

	}

}