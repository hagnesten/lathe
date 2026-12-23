#include "play/filtering/filtering.h"
#include "play/zones/zones.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"
#include "world/lines/lines.h"

void play::filtering_gather ( world::world& in, const drawing_eye& eye, stock::list < graphics::filter_item >& out ) {

	int32_t orders [ FILTERS_MOST ] = { };
	uint64_t keys [ FILTERS_MOST ] = { };
	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.filter_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count && out.count ( ) < FILTERS_MOST; r++ ) {

			world::entity one = chunk.ids [ r ];
			uint64_t key = world::scene_key ( in, one );
			lathe::filter_3d filter;
			lathe::zone_3d zone;
			graphics::filter_item made;

			world::cells_read ( in, one, in.types.filter_3d, filter );
			made.share = stock::clamp ( filter.share, 0.0f, 1.0f );

			if ( world::cells_read ( in, one, in.types.zone_3d, zone ) )
				made.share *= zones_share ( zone, drawing_place ( in, one ), eye.place );

			made.file = stock::name ( world::cells_text ( in, filter.file ) );

			if ( made.share <= 0.0f || made.file.empty ( ) || !world::world_shown ( in, one ) || ( world::world_has ( in, one, in.types.camera_3d ) && key + 1 != eye.camera ) )
				continue;

			made.picture = stock::name ( world::cells_text ( in, filter.picture ) );
			made.light = filter.stage == lathe::FILTER_3D_LIGHT;
			stock::bytes_copy ( made.own, &filter.own, 16 );

			int32_t place = out.count ( );

			out.push ( made );

			for ( ; place > 0 && ( orders [ place - 1 ] > filter.order || ( orders [ place - 1 ] == filter.order && keys [ place - 1 ] > key ) ); place-- ) {

				out [ place ] = out [ place - 1 ];
				orders [ place ] = orders [ place - 1 ];
				keys [ place ] = keys [ place - 1 ];

			}

			out [ place ] = made;
			orders [ place ] = filter.order;
			keys [ place ] = key;

		}

	}

}