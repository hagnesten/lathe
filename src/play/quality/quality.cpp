#include "play/quality/quality.h"
#include "stock/math/scalar/scalar.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"
#include "world/lines/lines.h"

lathe::quality_3d play::quality_of ( const lathe::quality_3d& from ) {

	lathe::quality_3d made;

	switch ( from.level ) {

		case lathe::QUALITY_3D_LOW:

			made.scale = 0.7f;
			made.samples = lathe::POST_3D_SAMPLES_2;
			made.shadows = 0.5f;
			made.detail = 4.0f;
			made.materials = lathe::QUALITY_3D_MATERIALS_LOW;
			made.creases = false;
			made.mirrors = false;
			made.rays = 0.0f;
			made.focus = false;
			made.motion = false;
			made.slanted = 2;
			made.halve_world = 1;
			made.halve_character = 1;
			made.halve_effect = 1;

			break;

		case lathe::QUALITY_3D_MEDIUM:

			made.scale = 0.85f;
			made.samples = lathe::POST_3D_SAMPLES_4;
			made.detail = 2.0f;
			made.materials = lathe::QUALITY_3D_MATERIALS_MEDIUM;
			made.mirrors = false;
			made.rays = 0.0f;
			made.slanted = 4;

			break;

		case lathe::QUALITY_3D_OWN: made = from; break;

		default: break;

	}

	made.level = from.level;

	return made;

}

lathe::quality_3d play::quality_find ( world::world& in ) {

	return quality_find ( in, computers_now ( ) );

}

lathe::quality_3d play::quality_find ( world::world& in, const computer& at ) {

	world::query_walk walk;
	world::query_chunk chunk;
	lathe::quality_3d found;
	uint64_t best = ~0ull;
	bool meant = false;

	while ( world::query_each ( in, in.types.quality_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			uint64_t key = world::scene_key ( in, chunk.ids [ r ] );
			bool asks = world::world_has ( in, chunk.ids [ r ], in.types.quality_for );

			if ( asks ) {

				lathe::quality_for rule;

				world::cells_read ( in, chunk.ids [ r ], in.types.quality_for, rule );

				if ( !computers_fit ( at, rule, world::cells_text ( in, rule.name ) ) )
					continue;

			}

			if ( asks == meant ? key >= best : meant )
				continue;

			world::cells_read ( in, chunk.ids [ r ], in.types.quality_3d, found );
			best = key;
			meant = asks;

		}

	}

	if ( in.quality_shown >= 0 )
		found.level = static_cast < uint32_t > ( in.quality_shown );

	if ( found.level == lathe::QUALITY_3D_DEVICE )
		found.level = computers_level ( at );

	return quality_of ( found );

}

int32_t play::quality_samples ( const lathe::quality_3d& limits, int32_t anti_aliasing ) {

	int32_t most = static_cast < int32_t > ( stock::min < uint32_t > ( limits.samples, lathe::POST_3D_SUPERSAMPLE ) );

	return anti_aliasing == POST_TEMPORAL ? anti_aliasing : stock::min ( anti_aliasing, most );

}

void play::quality_eye ( const lathe::quality_3d& limits, drawing_eye& eye ) {

	eye.scaling.scale = stock::max ( eye.scaling.scale * stock::clamp ( limits.scale, SCALING_LEAST, 1.0f ), SCALING_LEAST );
	eye.post.anti_aliasing = quality_samples ( limits, eye.post.anti_aliasing );
	eye.detail.error *= stock::clamp ( limits.detail, 1.0f, 64.0f );

	if ( !limits.creases )
		eye.post.crease.strength = eye.post.crease.bounce = 0.0f;

	if ( limits.rays <= 0.0f )
		eye.post.crease.rays_reach = 0.0f;

	if ( !limits.mirrors )
		eye.post.mirror.strength = 0.0f;

	eye.post.mirror.rays = stock::min ( eye.post.mirror.rays, limits.rays );
	eye.post.spill.rays = stock::min ( eye.post.spill.rays, limits.rays );

	if ( !limits.focus )
		eye.post.focus.scale = 0.0f;

	if ( !limits.motion )
		eye.post.motion.shutter = 0.0f;

}

void play::quality_light ( const lathe::quality_3d& limits, graphics::mesh_light& light ) {

	int32_t size = static_cast < int32_t > ( static_cast < float > ( light.ring_size ) * stock::clamp ( limits.shadows, 0.0f, 1.0f ) );

	light.quality = static_cast < float > ( stock::min < uint32_t > ( limits.materials, lathe::QUALITY_3D_MATERIALS_HIGH ) );
	light.slanted = stock::clamp ( limits.slanted, 1, DRAWING_SLANTED );

	const int32_t fewer [ MESH_PICTURE_GROUPS ] = { limits.halve_world, limits.halve_character, limits.halve_weapon, limits.halve_effect };

	for ( int32_t g = 0; g < MESH_PICTURE_GROUPS; g++ )
		light.fewer [ g ] = stock::clamp ( fewer [ g ], 0, QUALITY_FEWER_MOST );
	light.sun_shadows = light.sun_shadows && size > 0;
	light.sun_traced = light.sun_traced && limits.rays > 0.0f;

	for ( graphics::mesh_lamp& lamp : light.lamps )
		lamp.traced = lamp.traced && limits.rays > 0.0f;

	light.ring_size = stock::min ( stock::max ( size, QUALITY_RING_LEAST ), light.ring_size );

}