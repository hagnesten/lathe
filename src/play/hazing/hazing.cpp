#include "play/hazing/hazing.h"
#include "gpu/formats/formats.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/scalar/scalar.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/queries/queries.h"

void play::hazing_gather ( world::world& in, const drawing_eye& eye, double seconds, graphics::haze_scene& out ) {

	world::query_walk walk;
	world::query_chunk chunk;
	uint64_t best = ~0ull;

	out = graphics::haze_scene ( );

	if ( eye.flat > 0.0f )
		return;

	while ( world::query_each ( in, in.types.beam_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			uint64_t key = world::scene_key ( in, chunk.ids [ r ] );
			lathe::beam_3d beam;

			if ( key >= best )
				continue;

			world::cells_read ( in, chunk.ids [ r ], in.types.beam_3d, beam );
			out.on = true;
			out.sun = stock::clamp ( beam.sun, 0.0f, 10.0f );
			out.lamps = stock::clamp ( beam.lamps, 0.0f, 10.0f );
			out.forward = stock::clamp ( beam.forward, -0.9f, 0.9f );
			out.reach = stock::clamp ( beam.reach, 1.0f, 1000.0f );
			out.steps = static_cast < int32_t > ( stock::clamp < uint32_t > ( beam.steps, 4, HAZES_STEPS_MOST ) );
			best = key;

		}

	}

	hazing_mists ( in, eye, seconds, out );

}

void play::hazing_mists ( world::world& in, const drawing_eye& eye, double seconds, graphics::haze_scene& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.mist_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count && out.mists.count ( ) < HAZES_MISTS_MOST; r++ ) {

			world::entity one = chunk.ids [ r ];
			lathe::mist_3d mist;
			graphics::mist_item made;
			float tint [ 4 ];

			world::cells_read ( in, one, in.types.mist_3d, mist );

			world::placed_transform placed = drawing_place ( in, one );
			stock::vector3 half = { stock::abs ( mist.size.x * placed.scale.x ) * 0.5f, stock::abs ( mist.size.y * placed.scale.y ) * 0.5f, stock::abs ( mist.size.z * placed.scale.z ) * 0.5f };

			if ( mist.density <= 0.0f || half.x <= 0.0f || half.y <= 0.0f || half.z <= 0.0f || !world::world_shown ( in, one ) )
				continue;

			stock::vector3 place = { static_cast < float > ( placed.position.x - eye.place.x ), static_cast < float > ( placed.position.y - eye.place.y ), static_cast < float > ( placed.position.z - eye.place.z ) };
			const stock::vector3 ways [ 3 ] = { stock::rotate ( placed.rotation, { 1.0f, 0.0f, 0.0f } ) / half.x, stock::rotate ( placed.rotation, { 0.0f, 1.0f, 0.0f } ) / half.y, stock::rotate ( placed.rotation, { 0.0f, 0.0f, 1.0f } ) / half.z };

			for ( int32_t i = 0; i < 3; i++ ) {

				made.inward [ i * 4 ] = ways [ i ].x;
				made.inward [ i * 4 + 1 ] = ways [ i ].y;
				made.inward [ i * 4 + 2 ] = ways [ i ].z;
				made.inward [ i * 4 + 3 ] = -stock::dot ( ways [ i ], place );

			}

			gpu::format_srgb_light ( &mist.color.x, tint );
			made.half [ 0 ] = half.x;
			made.half [ 1 ] = half.y;
			made.half [ 2 ] = half.z;
			made.ball = mist.shape == lathe::MIST_3D_BALL;
			made.soft = stock::max ( mist.soft, 0.001f );
			made.density = stock::min ( mist.density, 100.0f );
			made.uneven = stock::clamp ( mist.uneven, 0.0f, 1.0f );
			made.puffs = stock::clamp ( mist.puffs, 0.05f, 1000.0f );
			made.drifted = static_cast < float > ( seconds * static_cast < double > ( mist.drift ) );

			for ( int32_t c = 0; c < 3; c++ )
				made.color [ c ] = tint [ c ];

			out.mists.push ( made );

		}

	}

}