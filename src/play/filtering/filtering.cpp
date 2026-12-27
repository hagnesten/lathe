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

void play::filtering_passes ( world::world& in, const drawing_eye& eye, stock::list < graphics::pass_item >& out ) {

	int32_t orders [ PASSES_MOST ] = { };
	uint64_t keys [ PASSES_MOST ] = { };
	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.pass_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count && out.count ( ) < PASSES_MOST; r++ ) {

			world::entity one = chunk.ids [ r ];
			uint64_t key = world::scene_key ( in, one );
			lathe::pass_3d pass;
			lathe::zone_3d zone;
			graphics::pass_item made;

			world::cells_read ( in, one, in.types.pass_3d, pass );
			made.file = stock::name ( world::cells_text ( in, pass.file ) );

			if ( made.file.empty ( ) || !world::world_shown ( in, one ) || ( world::world_has ( in, one, in.types.camera_3d ) && key + 1 != eye.camera ) )
				continue;

			if ( world::cells_read ( in, one, in.types.zone_3d, zone ) && zones_share ( zone, drawing_place ( in, one ), eye.place ) <= 0.0f )
				continue;

			made.stage = static_cast < graphics::pass_stage > ( stock::min ( pass.stage, static_cast < uint32_t > ( lathe::PASS_3D_SHOWN ) ) );
			made.picture = stock::name ( world::cells_text ( in, pass.picture ) );
			made.reads [ 0 ] = stock::name ( world::cells_text ( in, pass.first ) );
			made.reads [ 1 ] = stock::name ( world::cells_text ( in, pass.second ) );
			made.reads [ 2 ] = stock::name ( world::cells_text ( in, pass.third ) );
			made.writes = stock::name ( world::cells_text ( in, pass.writes ) );
			made.size = stock::clamp ( pass.size, PASSES_SIZE_LEAST, 1.0f );
			made.keep = pass.keep;
			stock::bytes_copy ( made.own, &pass.own, 16 );

			if ( made.writes.empty ( ) )
				made.writes = stock::name ( graphics::passes_lit ( made.stage ) ? PASSES_LIGHT : PASSES_PICTURE );

			int32_t place = out.count ( );

			out.push ( made );

			for ( ; place > 0 && ( orders [ place - 1 ] > pass.order || ( orders [ place - 1 ] == pass.order && keys [ place - 1 ] > key ) ); place-- ) {

				out [ place ] = out [ place - 1 ];
				orders [ place ] = orders [ place - 1 ];
				keys [ place ] = keys [ place - 1 ];

			}

			out [ place ] = made;
			orders [ place ] = pass.order;
			keys [ place ] = key;

		}

	}

}