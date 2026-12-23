#include "play/pixeling/pixeling.h"
#include "play/drawing/drawing.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"
#include "sdk/lathe/lathe.h"
#include "gpu/formats/formats.h"

void play::pixeling_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, graphics::scene_view& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.pixel_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			int32_t before = out.items.count ( );
			graphics::mesh_item item;
			graphics::texel_look look;
			lathe::pixel_3d wanted;

			if ( world::world_has ( in, one, in.types.liquid_3d ) || !world::cells_read ( in, one, in.types.pixel_3d, wanted ) )
				continue;

			if ( drawing_solid_read ( in, one, origin, sees, item ) )
				out.items.push ( stock::move ( item ) );
			else
				drawing_file_read ( in, one, origin, sees, out.items );

			if ( out.items.count ( ) == before )
				continue;

			look.pixels = wanted.pixels;
			look.palette = stock::text ( world::cells_text ( in, wanted.palette ) );
			gpu::format_srgb_light ( &wanted.outline.x, look.outline );

			for ( int32_t i = before; i < out.items.count ( ); i++ )
				out.items [ i ].look = out.looks.count ( );

			out.looks.push ( stock::move ( look ) );

		}

	}

}