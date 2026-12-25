#include "play/silvering/silvering.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/scalar/scalar.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"

void play::silvering_gather ( world::world& in, const drawing_eye& eye, stock::list < graphics::silver_item >& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	if ( eye.flat > 0.0f )
		return;

	while ( world::query_each ( in, in.types.flat_mirror_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			lathe::flat_mirror_3d mirror;
			graphics::silver_item made;

			world::cells_read ( in, one, in.types.flat_mirror_3d, mirror );

			world::placed_transform placed = drawing_place ( in, one );

			made.half [ 0 ] = stock::abs ( mirror.size.x * placed.scale.x ) * 0.5f;
			made.half [ 1 ] = stock::abs ( mirror.size.y * placed.scale.y ) * 0.5f;
			made.strength = stock::clamp ( mirror.strength, 0.0f, 1.0f );
			made.away = stock::max ( mirror.away, 0.01f );
			made.thick = stock::max ( mirror.thick, 0.0001f );

			if ( made.half [ 0 ] <= 0.0f || made.half [ 1 ] <= 0.0f || made.strength <= 0.0f || !world::world_shown ( in, one ) )
				continue;

			const stock::vector3 ways [ 3 ] = { stock::rotate ( placed.rotation, { -1.0f, 0.0f, 0.0f } ), stock::rotate ( placed.rotation, { 0.0f, 1.0f, 0.0f } ), stock::rotate ( placed.rotation, { 0.0f, 0.0f, -1.0f } ) };

			made.place [ 0 ] = static_cast < float > ( placed.position.x - eye.place.x );
			made.place [ 1 ] = static_cast < float > ( placed.position.y - eye.place.y );
			made.place [ 2 ] = static_cast < float > ( placed.position.z - eye.place.z );

			for ( int32_t i = 0; i < 3; i++ ) {

				made.ways [ i * 3 ] = ways [ i ].x;
				made.ways [ i * 3 + 1 ] = ways [ i ].y;
				made.ways [ i * 3 + 2 ] = ways [ i ].z;

			}

			out.push ( made );

		}

	}

}