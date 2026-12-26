#include "play/clouding/clouding.h"
#include "gpu/formats/formats.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/scalar/scalar.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/queries/queries.h"

float play::clouding_place ( double at, double drifted, double size ) {

	double turns = ( at - drifted ) / ( size * static_cast < double > ( CLOUDS_TILE ) * CLOUDS_TURNS );

	return static_cast < float > ( ( turns - stock::floor ( turns ) ) * CLOUDS_TURNS );

}

void play::clouding_gather ( world::world& in, const drawing_eye& eye, double seconds, graphics::cloud_layer& out ) {

	world::query_walk walk;
	world::query_chunk chunk;
	uint64_t best = ~0ull;

	out = graphics::cloud_layer ( );

	if ( eye.flat > 0.0f )
		return;

	while ( world::query_each ( in, in.types.cloud_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			uint64_t key = world::scene_key ( in, chunk.ids [ r ] );
			lathe::cloud_3d cloud;
			float tint [ 4 ];

			if ( key >= best || !world::world_shown ( in, chunk.ids [ r ] ) )
				continue;

			world::cells_read ( in, chunk.ids [ r ], in.types.cloud_3d, cloud );
			gpu::format_srgb_light ( &cloud.color.x, tint );

			for ( int32_t c = 0; c < 3; c++ )
				out.color [ c ] = tint [ c ];

			out.cover = stock::clamp ( cloud.cover, 0.0f, 1.0f );
			out.uneven = stock::clamp ( cloud.uneven, 0.0f, 1.0f );
			out.density = stock::clamp ( cloud.density, 0.0f, 1.0f );
			out.ragged = stock::clamp ( cloud.ragged, 0.0f, 1.0f );
			out.low = static_cast < float > ( static_cast < double > ( cloud.height ) - eye.place.y );
			out.sea = static_cast < float > ( -eye.place.y );
			out.thick = stock::clamp ( cloud.thick, 1.0f, 20000.0f );
			out.size = stock::clamp ( cloud.size, 10.0f, 100000.0f );
			out.reach = stock::clamp ( cloud.reach, 100.0f, 400000.0f );
			out.steps = static_cast < int32_t > ( stock::clamp < uint32_t > ( cloud.steps, 8, CLOUDS_STEPS_MOST ) );
			out.shadow = stock::clamp ( cloud.shadow, 0.0f, 1.0f );
			out.over = cloud.over;
			out.mirrored = cloud.mirrored;
			out.place [ 0 ] = clouding_place ( eye.place.x, seconds * static_cast < double > ( cloud.wind.x ), static_cast < double > ( out.size ) );
			out.place [ 1 ] = clouding_place ( eye.place.z, seconds * static_cast < double > ( cloud.wind.y ), static_cast < double > ( out.size ) );
			out.on = out.cover > 0.0f && out.density > 0.0f;
			best = key;

		}

	}

}