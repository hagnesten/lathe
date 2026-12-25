#include "play/surrounding/surrounding.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/queries/queries.h"

void play::surrounding_gather ( world::world& in, const drawing_eye& eye, stock::list < graphics::surround_item >& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	if ( eye.flat > 0.0f )
		return;

	while ( world::query_each ( in, in.types.surround_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			lathe::surround_3d around;
			graphics::surround_item made;

			world::cells_read ( in, one, in.types.surround_3d, around );

			world::placed_transform placed = drawing_place ( in, one );
			const float half [ 3 ] = { stock::abs ( around.size.x * placed.scale.x ) * 0.5f, stock::abs ( around.size.y * placed.scale.y ) * 0.5f, stock::abs ( around.size.z * placed.scale.z ) * 0.5f };

			if ( half [ 0 ] <= 0.0f || half [ 1 ] <= 0.0f || half [ 2 ] <= 0.0f || !world::world_shown ( in, one ) )
				continue;

			const stock::vector3 ways [ 3 ] = { stock::rotate ( placed.rotation, { 1.0f, 0.0f, 0.0f } ) / half [ 0 ], stock::rotate ( placed.rotation, { 0.0f, 1.0f, 0.0f } ) / half [ 1 ], stock::rotate ( placed.rotation, { 0.0f, 0.0f, 1.0f } ) / half [ 2 ] };
			stock::vector3 place = { static_cast < float > ( placed.position.x - eye.place.x ), static_cast < float > ( placed.position.y - eye.place.y ), static_cast < float > ( placed.position.z - eye.place.z ) };

			made.id = world::scene_key ( in, one );
			made.place [ 0 ] = place.x;
			made.place [ 1 ] = place.y;
			made.place [ 2 ] = place.z;

			for ( int32_t i = 0; i < 3; i++ ) {

				made.half [ i ] = half [ i ];
				made.inward [ i * 4 ] = ways [ i ].x;
				made.inward [ i * 4 + 1 ] = ways [ i ].y;
				made.inward [ i * 4 + 2 ] = ways [ i ].z;
				made.inward [ i * 4 + 3 ] = -stock::dot ( ways [ i ], place );

			}

			made.soft = stock::max ( around.soft, 0.001f );
			made.strength = stock::clamp ( around.strength, 0.0f, 1.0f );
			made.light = stock::clamp ( around.light, 0.0f, 1.0f );
			made.bounces = static_cast < int32_t > ( stock::min < uint32_t > ( around.bounces, SURROUNDS_BOUNCES_MOST ) );
			made.live = around.live;
			made.picture = stock::name ( world::cells_text ( in, around.picture ) );

			stock::vector3 ahead = stock::rotate ( placed.rotation, { 0.0f, 0.0f, -1.0f } );

			made.turn = stock::atan2 ( -ahead.x, -ahead.z );
			out.push ( made );

		}

	}

}