#include "tests/regions_tests/regions_tests.h"
#include "play/zones/zones.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"

world::entity tests::regions_camera ( world::world& game, double across ) {

	const double place [ 3 ] = { across, 0.0, 0.0 };
	lathe::camera_3d lens;
	lathe::post_3d post;

	world::world_start ( game );
	post.vignette = 0.2f;
	post.anti_aliasing = lathe::POST_3D_SAMPLES_8;

	world::entity camera = world::world_create ( game );

	stock::bytes_copy ( world::world_add ( game, camera, game.types.position ), place, 24 );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lens ) );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.post_3d ), &post, sizeof ( post ) );

	return camera;

}

world::entity tests::regions_make ( world::world& game, const lathe::zone_3d& zone ) {

	const double place [ 3 ] = { };
	world::entity made = world::world_create ( game );

	stock::bytes_copy ( world::world_add ( game, made, game.types.position ), place, 24 );
	stock::bytes_copy ( world::world_add ( game, made, game.types.zone_3d ), &zone, sizeof ( zone ) );

	return made;

}

void tests::regions_reach_as_far_as_they_say ( check& report ) {

	const float half = 0.70710678f;
	lathe::zone_3d zone;
	world::placed_transform placed;

	zone.size = { 4.0f, 2.0f, 6.0f };
	zone.soft = 2.0f;
	report.expect ( play::zones_share ( zone, placed, { 1.9, 0.9, -2.9 } ) == 1.0f, "all of a zone counts inside its box" );
	report.expect ( play::zones_share ( zone, placed, { 3.0, 0.0, 0.0 } ) == 0.5f && play::zones_share ( zone, placed, { 0.0, 2.5, 0.0 } ) == 0.25f && play::zones_share ( zone, placed, { 4.0, 0.0, 0.0 } ) == 0.0f, "and it fades to nothing over the two meters around it" );
	report.expect ( stock::abs ( play::zones_share ( zone, placed, { 2.6, 1.8, 0.0 } ) - 0.5f ) < 0.0001f, "past a corner the way to it counts: 0.6 and 0.8 meters off is one meter" );
	zone.share = 0.5f;
	placed.rotation = { 0.0f, half, 0.0f, half };
	placed.scale = { 2.0f, 1.0f, 1.0f };
	report.expect ( stock::abs ( play::zones_share ( zone, placed, { 0.0, 0.0, 3.9 } ) - 0.5f ) < 0.0001f && stock::abs ( play::zones_share ( zone, placed, { 4.0, 0.0, 0.0 } ) - 0.25f ) < 0.0001f, "a box turned a quarter and twice as wide reaches four meters along the other way, at half its look" );
	zone.shape = lathe::ZONE_3D_BALL;
	zone.share = 1.0f;
	placed = world::placed_transform ( );
	placed.position = { 1000000.0, 0.0, 0.0 };
	report.expect ( play::zones_share ( zone, placed, { 1000001.2, 1.6, 0.0 } ) == 1.0f && stock::abs ( play::zones_share ( zone, placed, { 1000000.0, 0.0, 3.0 } ) - 0.5f ) < 0.0001f, "a ball is as wide as its first size, and a thousand kilometers away works the same" );
	zone.shape = lathe::ZONE_3D_EVERYWHERE;
	report.expect ( play::zones_share ( zone, placed, { 0.0, 0.0, 0.0 } ) == 1.0f, "everywhere has no end" );

}

void tests::regions_mix_into_the_camera ( check& report ) {

	world::world game;
	play::drawing_eye eye;
	lathe::zone_3d zone;
	lathe::post_3d post;
	lathe::crease_3d creases;

	world::entity camera = regions_camera ( game, 2.5 );
	world::entity one = regions_make ( game, zone );

	post.vignette = 1.0f;
	post.tone = lathe::POST_3D_NONE;
	post.anti_aliasing = lathe::POST_3D_ALIASED;
	creases.strength = 1.0f;
	creases.reach = 0.3f;
	stock::bytes_copy ( world::world_add ( game, one, game.types.post_3d ), &post, sizeof ( post ) );
	stock::bytes_copy ( world::world_add ( game, one, game.types.crease_3d ), &creases, sizeof ( creases ) );
	report.expect ( play::drawing_find_eye ( game, eye ), "the scene has a camera" );
	report.expect ( stock::abs ( eye.post.vignette - 0.6f ) < 0.0001f, "half a meter outside a zone that fades over one, the picture is halfway between 0.2 and 1" );
	report.expect ( eye.post.crease.strength == 0.5f && eye.post.crease.reach == 0.3f, "creases the camera does without grow from nothing at the zone's own reach" );
	report.same ( eye.post.anti_aliasing, POST_SAMPLES_8, "and the camera keeps its samples" );

	const double inside [ 3 ] = { 0.5, 0.0, 0.0 };
	const double away [ 3 ] = { 9.0, 0.0, 0.0 };

	stock::bytes_copy ( world::world_write ( game, camera, game.types.position ), inside, 24 );
	play::drawing_find_eye ( game, eye );
	report.expect ( eye.post.vignette == 1.0f && eye.post.tone == POST_TONE_NONE && eye.post.crease.strength == 1.0f, "inside, the look is the zone's" );
	stock::bytes_copy ( world::world_write ( game, camera, game.types.position ), away, 24 );
	play::drawing_find_eye ( game, eye );
	report.expect ( eye.post.vignette == 0.2f && eye.post.crease.strength == 0.0f, "and away from it the camera's own" );

}

void tests::regions_lie_over_each_other_in_order ( check& report ) {

	world::world game;
	play::drawing_eye eye;
	const float exposures [ 3 ] = { 3.0f, 1.0f, 2.0f };
	const int32_t orders [ 3 ] = { 5, -1, 2 };
	const float shares [ 3 ] = { 0.5f, 1.0f, 1.0f };

	regions_camera ( game, 0.0 );

	for ( int32_t i = 0; i < 3; i++ ) {

		lathe::zone_3d zone;
		lathe::post_3d post;

		zone.shape = lathe::ZONE_3D_EVERYWHERE;
		zone.order = orders [ i ];
		zone.share = shares [ i ];
		post.exposure = exposures [ i ];
		stock::bytes_copy ( world::world_add ( game, regions_make ( game, zone ), game.types.post_3d ), &post, sizeof ( post ) );

	}

	play::drawing_find_eye ( game, eye );
	report.expect ( stock::abs ( eye.post.exposure - 2.5f ) < 0.0001f, "a zone of order 5 lies half over one of order 2, which hides the one below it" );

}

void tests::regions_change_color_tables_halfway ( check& report ) {

	graphics::grading_settings from;
	graphics::grading_settings to;

	from.table = "cold.cube";
	from.table_share = 1.0f;
	to.table = "warm.cube";
	to.table_share = 0.8f;

	graphics::grading_settings early = from;
	graphics::grading_settings late = from;
	graphics::grading_settings bare = from;

	play::zones_grading ( early, to, 0.25f );
	play::zones_grading ( late, to, 0.75f );
	to.table = stock::name ( );
	play::zones_grading ( bare, to, 0.25f );
	report.expect ( early.table == stock::name ( "cold.cube" ) && stock::abs ( early.table_share - 0.75f ) < 0.0001f, "a quarter in, three quarters of the camera's table are left" );
	report.expect ( late.table == stock::name ( "warm.cube" ) && stock::abs ( late.table_share - 0.6f ) < 0.0001f, "and three quarters in, three quarters of the zone's" );
	report.expect ( bare.table == stock::name ( "cold.cube" ) && stock::abs ( bare.table_share - 0.75f ) < 0.0001f, "a zone graded without a table fades the camera's out" );

}

void tests::regions_tests ( suite& into ) {

	into.add ( "regions_reach_as_far_as_they_say", regions_reach_as_far_as_they_say );
	into.add ( "regions_mix_into_the_camera", regions_mix_into_the_camera );
	into.add ( "regions_lie_over_each_other_in_order", regions_lie_over_each_other_in_order );
	into.add ( "regions_change_color_tables_halfway", regions_change_color_tables_halfway );

}