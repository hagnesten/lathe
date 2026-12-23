#include "play/decals/decals.h"
#include "play/drawing/drawing.h"
#include "play/framing/framing.h"
#include "gpu/formats/formats.h"
#include "sdk/lathe/lathe.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"

void play::decals_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::decal_item >& out ) {

	if ( in.types.decal_3d < 0 )
		return;

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.decal_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];

			if ( !framing_shown ( in, one, sees ) )
				continue;

			lathe::decal_3d decal;
			graphics::decal_item made;
			graphics::mesh_item worn;

			world::cells_read ( in, one, in.types.decal_3d, decal );
			drawing_item_place ( in, one, origin, worn );

			if ( drawing_material ( in, one, worn ) ) {

				made.metal = 1.0f;
				made.rough = 1.0f;

			} else {

				made.metal = decal.metal;
				made.rough = decal.rough;

			}

			for ( int32_t c = 0; c < 3; c++ ) {

				made.model [ c ] = worn.model [ c ] * decal.size.x;
				made.model [ 4 + c ] = worn.model [ 4 + c ] * decal.size.y;
				made.model [ 8 + c ] = worn.model [ 8 + c ] * decal.size.z;
				made.model [ 12 + c ] = worn.model [ 12 + c ];

			}

			gpu::format_srgb_light ( &decal.color.x, made.color );
			stock::bytes_copy ( made.own, worn.own, 16 );
			made.picture = stock::name ( world::cells_text ( in, decal.picture ) );
			made.material = worn.material;
			made.turn = decal.turn;
			made.soft = decal.soft;
			made.layers = worn.layers;
			made.order = decal.order;
			out.push ( made );

		}

	}

}