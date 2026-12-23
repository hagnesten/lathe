#include "tests/quality_tests/quality_tests.h"
#include "play/quality/quality.h"
#include "play/readying/readying.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"

world::entity tests::quality_scene ( world::world& game, uint32_t level ) {

	const double place [ 3 ] = { 0.0, 1.0, 4.0 };
	lathe::camera_3d lens;
	lathe::post_3d post;
	lathe::crease_3d creases;
	lathe::mirror_3d mirror;
	lathe::motion_3d motion;
	lathe::quality_3d quality;

	world::world_start ( game );
	post.anti_aliasing = lathe::POST_3D_SAMPLES_8;
	quality.level = level;

	world::entity camera = world::world_create ( game );
	world::entity setting = world::world_create ( game );

	stock::bytes_copy ( world::world_add ( game, camera, game.types.position ), place, 24 );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lens ) );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.post_3d ), &post, sizeof ( post ) );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.crease_3d ), &creases, sizeof ( creases ) );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.mirror_3d ), &mirror, sizeof ( mirror ) );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.motion_3d ), &motion, sizeof ( motion ) );
	stock::bytes_copy ( world::world_add ( game, setting, game.types.quality_3d ), &quality, sizeof ( quality ) );

	return setting;

}

void tests::quality_levels_take_away ( check& report ) {

	const float scales [ 3 ] = { 0.7f, 0.85f, 1.0f };
	const int32_t samples [ 3 ] = { POST_SAMPLES_2, POST_SAMPLES_4, POST_SAMPLES_8 };
	const int32_t rings [ 3 ] = { 512, 1024, 1024 };
	const float errors [ 3 ] = { 4.0f, 2.0f, 1.0f };

	for ( uint32_t level = 0; level < 3; level++ ) {

		world::world game;
		play::drawing_eye eye;
		graphics::mesh_light light;

		quality_scene ( game, level );
		light.sun_shadows = true;
		light.ring_size = 1024;
		report.expect ( play::drawing_find_eye ( game, eye ), "the scene has a camera" );

		lathe::quality_3d limits = play::quality_find ( game );

		play::quality_eye ( limits, eye );
		play::quality_light ( limits, light );
		report.expect ( eye.scaling.scale == scales [ level ] && eye.post.anti_aliasing == samples [ level ] && eye.detail.error == errors [ level ] && light.ring_size == rings [ level ] && light.sun_shadows, "a level sets the size, the samples, the detail and the shadows" );
		report.same ( static_cast < int32_t > ( light.quality ), static_cast < int32_t > ( level ), "and tells materials which it is" );
		report.expect ( ( eye.post.crease.strength > 0.0f ) == ( level > 0 ) && ( eye.post.motion.shutter > 0.0f ) == ( level > 0 ) && ( eye.post.mirror.strength > 0.0f ) == ( level > 1 ), "and leaves out what it is too slow for" );

	}

	lathe::quality_3d low;

	low.level = lathe::QUALITY_3D_LOW;
	low = play::quality_of ( low );
	report.expect ( play::quality_samples ( low, POST_ALIASED ) == POST_ALIASED && play::quality_samples ( low, POST_TEMPORAL ) == POST_TEMPORAL, "no level adds samples, and temporal stays" );

}

void tests::quality_own_follows_its_fields ( check& report ) {

	world::world game;
	play::drawing_eye eye;
	graphics::mesh_light light;
	world::entity setting = quality_scene ( game, lathe::QUALITY_3D_LOW );
	lathe::quality_3d own;

	own.level = lathe::QUALITY_3D_OWN;
	own.scale = 0.5f;
	own.shadows = 0.0f;
	own.creases = false;
	world::cells_write ( game, setting, game.types.quality_3d, own );
	light.sun_shadows = true;
	play::drawing_find_eye ( game, eye );

	lathe::quality_3d limits = play::quality_find ( game );

	play::quality_eye ( limits, eye );
	play::quality_light ( limits, light );
	report.expect ( eye.scaling.scale == 0.5f && eye.post.anti_aliasing == POST_SAMPLES_8 && !light.sun_shadows && eye.post.crease.strength == 0.0f && eye.post.mirror.strength > 0.0f, "own takes away what its fields say and nothing else, from the next frame on" );

}

void tests::quality_readies_every_level ( check& report ) {

	world::world game;
	graphics::ready_wish wish;

	quality_scene ( game, lathe::QUALITY_3D_HIGH );
	play::readying_world ( game, wish );
	report.expect ( wish.samples.find ( 2 ) >= 0 && wish.samples.find ( 4 ) >= 0 && wish.samples.find ( 8 ) >= 0, "the samples of every level are compiled before the first frame" );

}

void tests::quality_tests ( suite& into ) {

	into.add ( "quality_levels_take_away", quality_levels_take_away );
	into.add ( "quality_own_follows_its_fields", quality_own_follows_its_fields );
	into.add ( "quality_readies_every_level", quality_readies_every_level );

}