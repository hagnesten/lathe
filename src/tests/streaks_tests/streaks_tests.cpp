#include "tests/streaks_tests/streaks_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "gpu/formats/formats.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/links/smoothing/smoothing.h"

bool tests::streaks_begin ( check& report, materials_case& one ) {

	if ( !materials_begin ( report, one ) )
		return false;

	one.size = STREAKS_TEST_SIZE;
	one.light.output = MESH_OUTPUT_LIT;
	one.motion.shutter = 0.05f;
	one.motion.most = 0.05f;
	one.items.push ( materials_pane ( "gray.material", 0.5f, 0.0f ) );

	for ( int32_t c = 0; c < 3; c++ )
		one.light.sun_color [ c ] = 0.0f;

	return report.expect ( materials_write ( one, "gray.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\nglow 0.5 0.5 0.5 1\nglow_strength 1\n" ), "a gray light is written" );

}

void tests::streaks_move ( materials_case& one, float x ) {

	graphics::streak_mover mover;
	stock::matrix4 model;

	stock::bytes_copy ( &model, one.items [ 0 ].model, 64 );
	model = stock::translation ( { -x, 0.0f, 0.0f } ) * model;
	stock::bytes_copy ( mover.model, one.items [ 0 ].model, 64 );
	stock::bytes_copy ( mover.before, &model, 64 );
	one.movers.push ( mover );

}

double tests::streaks_light ( const stock::list < uint8_t >& pixels, int32_t x ) {

	double sum = 0.0;

	for ( int32_t y = 126; y < 130; y++ )
		sum += static_cast < double > ( gpu::format_srgb_decode ( static_cast < float > ( pixels [ ( y * STREAKS_TEST_SIZE + x ) * 4 ] ) / 255.0f ) );

	return sum * 0.25 / 0.2140;

}

void tests::streaks_expect_ramp ( check& report, const char* what, const stock::list < uint8_t >& pixels, double edge, double wide ) {

	double worst = 0.0;

	for ( int32_t x = STREAKS_TEST_SIZE / 2; x < STREAKS_TEST_SIZE; x++ )
		worst = stock::max ( worst, stock::abs ( streaks_light ( pixels, x ) - stock::clamp ( 0.5 - ( x + 0.5 - edge ) / wide, 0.0, 1.0 ) ) );

	report.expect ( worst < 0.09, stock::writer ( ).add ( what ).add ( " fades out evenly over " ).fixed ( wide, 1 ).add ( " pixels, at most " ).fixed ( worst, 3 ).add ( " off" ).get ( ) );

}

void tests::streaks_blur_what_moves ( check& report ) {

	materials_case one;
	stock::list < uint8_t > still;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && streaks_begin ( report, one ) ) {

		one.motion.shutter = 0.0f;

		bool drawn = materials_draw ( report, on, one, still );

		one.motion.shutter = 0.05f;

		if ( drawn && materials_draw ( report, on, one, pixels ) )
			report.expect ( materials_apart ( still, pixels ) == 0, "a picture in which nothing moves is the same to the last bit" );

		streaks_move ( one, 0.078125f );

		if ( materials_draw ( report, on, one, pixels ) )
			streaks_expect_ramp ( report, "the edge of a pane that moved 10 pixels while the shutter was open", pixels, 160.0, 10.0 );

		one.motion.most = 0.02f;

		if ( materials_draw ( report, on, one, pixels ) )
			streaks_expect_ramp ( report, "held to 2% of the height its edge", pixels, 160.0, 5.12 );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::streaks_blur_with_the_camera ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && streaks_begin ( report, one ) ) {

		one.origin_step = 0.03125;
		one.time_step = 1.0 / 60.0;

		if ( materials_draw ( report, on, one, pixels, 2 ) )
			streaks_expect_ramp ( report, "with the camera going 4 pixels aside in each of 60 frames a second and the shutter open for three, the edge of a pane", pixels, 160.0, 12.0 );

		one.motion.camera = 0.0f;

		if ( materials_draw ( report, on, one, pixels, 2 ) )
			streaks_expect_ramp ( report, "without the camera's share it", pixels, 160.0, 1.0 );

		one.motion.camera = 1.0f;
		streaks_move ( one, 0.09375f );

		if ( materials_draw ( report, on, one, pixels, 2 ) )
			streaks_expect_ramp ( report, "a pane that keeps up with the camera", pixels, 160.0, 1.0 );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::streaks_follow_a_turning_box ( check& report ) {

	graphics::streak_mover mover;
	graphics::streak_row row;
	const float low [ 3 ] = { -0.5f, 0.0f, -0.5f };
	const float high [ 3 ] = { 0.5f, 2.0f, 0.5f };
	stock::matrix4 model = stock::translation ( { 3.0f, 1.0f, -5.0f } ) * stock::scaling ( { 2.0f, 1.0f, 1.0f } );
	stock::transform turned;

	turned.position = { 3.0f, 1.0f, -5.0f };
	turned.rotation = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float * 0.5f );
	turned.scale = { 2.0f, 1.0f, 1.0f };

	stock::matrix4 before = stock::transform_matrix ( turned );

	stock::bytes_copy ( mover.model, &model, 64 );
	stock::bytes_copy ( mover.before, &before, 64 );

	if ( !report.expect ( graphics::streaks_row ( mover, low, high, row ), "a box that turned is followed" ) )
		return;

	const float at [ 4 ] = { 4.0f, 1.5f, -5.0f, 1.0f };
	float was [ 3 ] = { };

	for ( int32_t r = 0; r < 3; r++ )
		for ( int32_t c = 0; c < 4; c++ )
			was [ r ] += row.moved [ r ] [ c ] * at [ c ];

	report.expect ( stock::abs ( was [ 0 ] - 3.0f ) + stock::abs ( was [ 1 ] - 1.5f ) + stock::abs ( was [ 2 ] + 6.0f ) < 0.0001f, "a point 1 m to the right of its axis was 1 m behind it a quarter turn before" );
	report.expect ( stock::abs ( row.middle [ 1 ] - 2.0f ) < 0.0001f && stock::abs ( row.across [ 0 ] - 1.01f ) < 0.0001f && stock::abs ( row.up [ 1 ] - 1.01f ) < 0.0001f, "and its box reaches 1 cm past what it holds" );

}

void tests::streaks_come_from_the_component ( check& report ) {

	world::world game;
	world::smoothing smooth;
	play::drawing_eye eye;
	lathe::camera_3d lens;
	lathe::photo_3d photo;
	lathe::motion_3d motion;
	lathe::mesh_3d mesh;
	stock::list < graphics::streak_mover > movers;

	world::world_start ( game );

	const int32_t kinds [ 2 ] = { game.types.position, game.types.mesh_3d };
	world::entity camera = world::world_create ( game );
	world::entity ball = world::world_create_with ( game, kinds, 2 );
	world::entity wall = world::world_create_with ( game, kinds, 2 );

	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lens ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.motion.shutter == 0.0f, "a camera without motion_3d freezes what moves" );
	photo.shutter = 50.0f;
	motion.blur = 2.0f;
	motion.camera = 0.25f;
	motion.most = 1.0f;
	motion.steps = 1000;
	stock::bytes_copy ( world::world_add ( game, camera, game.types.photo_3d ), &photo, sizeof ( photo ) );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.motion_3d ), &motion, sizeof ( motion ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && stock::abs ( eye.post.motion.shutter - 0.04f ) < 0.00001f && eye.post.motion.camera == 0.25f && eye.post.motion.most == 0.05f && eye.post.motion.steps == 64, "one with it leaves the shutter of its photo_3d open for blur times 1/50 of a second" );

	world::cells_write ( game, ball, game.types.position, stock::vector3d { 1.0, 0.0, 0.0 } );
	world::cells_write ( game, wall, game.types.position, stock::vector3d { 9.0, 0.0, 0.0 } );
	world::cells_write ( game, ball, game.types.mesh_3d, mesh );
	world::cells_write ( game, wall, game.types.mesh_3d, mesh );
	world::smoothing_capture ( smooth, game );
	game.tick++;
	world::cells_write ( game, ball, game.types.position, stock::vector3d { 1.5, 0.0, 0.0 } );
	game.last = &smooth;
	play::drawing_movers_gather ( game, { 1.0, 0.0, 0.0 }, 0.04f, 0.02, movers );
	game.last = nullptr;
	report.expect ( movers.count ( ) == 1 && movers [ 0 ].model [ 12 ] == 0.5f && stock::abs ( movers [ 0 ].before [ 12 ] + 0.5f ) < 0.0001f, "of a wall and a ball that went half a meter in a tick of 1/50 s, only the ball is followed, over the meter it goes in 1/25 s" );

}

void tests::streaks_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && streaks_begin ( report, one );

	if ( drawn ) {

		streaks_move ( one, 0.0625f );
		one.items.push ( materials_pane ( "gray.material", 0.3f, -1.0f ) );
		one.origin_step = 0.01;
		one.time_step = 1.0 / 60.0;
		drawn = materials_draw ( report, on, one, pixels [ 0 ], 2 );

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "streaks_match_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ], 2 );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i++ )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 3 ? 1 : 0;

		report.expect ( drawn && off <= pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "a picture with a moving pane and camera is within 3 of 255 of the processor's in all but " ).number ( off ).add ( " of 262144 values" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::streaks_tests ( suite& into ) {

	into.add ( "streaks_blur_what_moves", streaks_blur_what_moves );
	into.add ( "streaks_blur_with_the_camera", streaks_blur_with_the_camera );
	into.add ( "streaks_follow_a_turning_box", streaks_follow_a_turning_box );
	into.add ( "streaks_come_from_the_component", streaks_come_from_the_component );
	into.add ( "streaks_match_on_the_graphics_card", streaks_match_on_the_graphics_card );

}