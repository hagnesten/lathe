#include "play/flaring/flaring.h"
#include "gpu/formats/formats.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/queries/queries.h"

float play::flaring_faced ( const lathe::light_3d& light, stock::vector3 toward, stock::vector3 to_eye ) {

	float facing = stock::dot ( toward, stock::normalize ( to_eye ) );

	if ( light.kind == lathe::LIGHT_3D_AREA )
		return stock::max ( facing, 0.0f );

	if ( light.kind != lathe::LIGHT_3D_SPOT )
		return 1.0f;

	float outer = stock::cos ( stock::clamp ( light.cone, 1.0f, 179.0f ) * 0.5f * stock::pi_float / 180.0f );
	float inner = stock::cos ( stock::clamp ( stock::min ( light.inner, light.cone ), 0.0f, 179.0f ) * 0.5f * stock::pi_float / 180.0f );

	return stock::clamp ( ( facing - outer ) / stock::max ( inner - outer, 0.0001f ), 0.0f, 1.0f );

}

void play::flaring_gather ( world::world& in, const drawing_eye& eye, stock::list < graphics::flare_item >& out, graphics::flare_screen& screen ) {

	world::query_walk walk;
	world::query_chunk chunk;

	if ( eye.flat > 0.0f )
		return;

	while ( world::query_each ( in, in.types.flare_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			lathe::flare_3d flare;
			lathe::light_3d light;
			graphics::flare_item made;
			float tint [ 4 ];

			world::cells_read ( in, one, in.types.flare_3d, flare );
			gpu::format_srgb_light ( &flare.color.x, tint );
			made.ghosts = static_cast < int32_t > ( stock::min < uint32_t > ( flare.ghosts, FLARES_GHOSTS ) );
			made.spread = stock::clamp ( flare.spread, 0.0f, 4.0f );
			made.halo = stock::max ( flare.halo, 0.0f );
			made.fringe = stock::clamp ( flare.fringe, 0.0f, 2.0f );

			for ( int32_t c = 0; c < 3; c++ )
				made.color [ c ] = tint [ c ] * stock::max ( flare.strength, 0.0f );

			if ( flare.strength <= 0.0f || !world::world_shown ( in, one ) )
				continue;

			if ( world::world_has ( in, one, in.types.camera_3d ) && world::scene_key ( in, one ) + 1 == eye.camera ) {

				screen.on = true;
				screen.threshold = stock::max ( flare.threshold, 0.0f );
				screen.ghosts = made.ghosts;
				screen.spread = made.spread;
				screen.halo = made.halo;
				screen.fringe = made.fringe;

				for ( int32_t c = 0; c < 3; c++ )
					screen.color [ c ] = made.color [ c ];

			}

			if ( out.count ( ) == FLARES_MOST || !world::cells_read ( in, one, in.types.light_3d, light ) || light.intensity <= 0.0f )
				continue;

			world::placed_transform placed = drawing_place ( in, one );
			stock::vector3 toward = stock::rotate ( placed.rotation, { 0.0f, 0.0f, -1.0f } );
			stock::vector3 place = { static_cast < float > ( placed.position.x - eye.place.x ), static_cast < float > ( placed.position.y - eye.place.y ), static_cast < float > ( placed.position.z - eye.place.z ) };

			made.sun = light.kind == lathe::LIGHT_3D_SUN;

			if ( made.sun )
				place = { -toward.x, -toward.y, -toward.z };

			float faced = made.sun ? 1.0f : flaring_faced ( light, toward, { -place.x, -place.y, -place.z } );
			float lit [ 4 ];

			gpu::format_srgb_light ( &light.color.x, lit );

			float most = stock::max ( stock::max ( lit [ 0 ], lit [ 1 ] ), stock::max ( lit [ 2 ], 0.0001f ) );

			if ( faced <= 0.0f )
				continue;

			for ( int32_t c = 0; c < 3; c++ )
				made.color [ c ] *= lit [ c ] / most * faced;

			made.position [ 0 ] = place.x;
			made.position [ 1 ] = place.y;
			made.position [ 2 ] = place.z;
			made.size = stock::clamp ( flare.size, 0.0f, 8.0f );
			made.streak = stock::max ( flare.streak, 0.0f );
			made.turn = flare.turn;
			made.near = stock::max ( flare.near, 0.0f );
			out.push ( made );

		}

	}

}