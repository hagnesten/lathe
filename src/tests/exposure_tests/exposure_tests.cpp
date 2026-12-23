#include "tests/exposure_tests/exposure_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "gpu/formats/formats.h"
#include "play/drawing/drawing.h"
#include "world/resources/resources.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::exposure_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const exposure_case& one = *static_cast < const exposure_case* > ( given );
	bool fine = true;

	for ( int32_t s = 0; fine && s < one.steps; s++ ) {

		graphics::scene_view view;
		stock::matrix4 both = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f ) * stock::look_at ( { 0.0f, 0.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );

		stock::bytes_copy ( view.view_projection, &both, 64 );
		view.eye [ 2 ] = 3.0f;
		view.post.eye = one.eye;
		view.camera = 1;
		view.time = one.times [ s ];

		for ( int32_t c = 0; c < 3; c++ ) {

			view.clear [ c ] = one.light [ s ];
			view.light.sun [ c ] = c == 2 ? -1.0f : 0.0f;
			view.light.sun_color [ c ] = one.post > 0.0f ? 0.0f : 20.0f;
			view.light.ambient [ c ] = 0.0f;

		}

		if ( one.ball > 0.0f ) {

			graphics::mesh_item ball;
			stock::matrix4 size = stock::scaling ( { one.ball, one.ball, one.ball } );

			ball.shape = graphics::solid::SPHERE;
			stock::bytes_copy ( ball.model, &size, 64 );
			view.items.push ( ball );

		}

		if ( one.post > 0.0f ) {

			graphics::mesh_item post;
			stock::matrix4 place = stock::translation ( { 0.0f, 1.0f, 0.0f } ) * stock::scaling ( { one.post, 2.0f, 0.1f } );

			stock::bytes_copy ( post.model, &place, 64 );
			view.items.push ( post );

		}

		fine = graphics::canvas_scene ( paint, view, 0.0f, 0.0f, EXPOSURE_TEST_SIZE, EXPOSURE_TEST_SIZE );

	}

	return fine;

}

bool tests::exposure_draw ( check& report, gpu::device on, exposure_case& one, stock::list < uint8_t >& pixels ) {

	stock::text why;
	bool drawn = graphics::offscreen_draw ( on, EXPOSURE_TEST_SIZE, EXPOSURE_TEST_SIZE, nullptr, exposure_fill, &one, pixels, why );

	return report.expect ( drawn && pixels.count ( ) == EXPOSURE_TEST_SIZE * EXPOSURE_TEST_SIZE * 4, why.empty ( ) ? "the scene is drawn" : why.get ( ) );

}

int32_t tests::exposure_corner ( check& report, gpu::device on, exposure_case& one ) {

	stock::list < uint8_t > pixels;

	return exposure_draw ( report, on, one, pixels ) ? pixels [ 0 ] : -1;

}

int32_t tests::exposure_shown ( float light ) {

	return static_cast < int32_t > ( gpu::format_srgb_encode ( light ) * 255.0f + 0.5f );

}

void tests::exposure_brings_any_light_to_middle_gray ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	exposure_case one;

	one.eye.automatic = true;
	one.light [ 0 ] = 0.02f;

	int32_t dim = exposure_corner ( report, on, one );

	one.light [ 0 ] = 2.0f;

	int32_t bright = exposure_corner ( report, on, one );

	one.light [ 0 ] = 0.02f;
	one.eye.most = 1.0f;

	int32_t held = exposure_corner ( report, on, one );

	gpu::device_close ( on );

	stock::writer said;

	said.add ( "light of 0.02 and of 2 both show as middle gray, 118: " ).number ( dim ).add ( " and " ).number ( bright );
	report.expect ( stock::abs ( dim - 118 ) <= 1 && stock::abs ( bright - 118 ) <= 1, said.get ( ) );
	said = stock::writer ( );
	said.add ( "held to one stop up, 0.02 shows as 0.04, which is 56: " ).number ( held );
	report.expect ( stock::abs ( held - 56 ) <= 1, said.get ( ) );

}

void tests::exposure_keeps_nights_dark_and_deserts_bright ( check& report ) {

	const float lights [ 4 ] = { 0.0225f, 0.0028125f, 0.0028125f, 1.44f };
	const float spans [ 4 ] = { 6.0f, 6.0f, 3.0f, 6.0f };
	const float shown [ 4 ] = { 0.09f, 0.045f, 0.045f, 0.36f };
	const char* said [ 4 ] = { "three stops too dark with a span of six takes half of the two stops off", "six stops too dark takes both", "beyond the span no more is taken", "three stops too bright adds half of two" };
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	for ( int32_t i = 0; i < 4; i++ ) {

		exposure_case one;

		one.eye.automatic = true;
		one.eye.least = -8.0f;
		one.eye.most = 8.0f;
		one.eye.dim = -2.0f;
		one.eye.bright = 2.0f;
		one.eye.span = spans [ i ];
		one.light [ 0 ] = lights [ i ];

		int32_t seen = exposure_corner ( report, on, one );

		report.expect ( stock::abs ( seen - exposure_shown ( shown [ i ] ) ) <= 1, stock::writer ( ).add ( said [ i ] ).add ( ": " ).number ( seen ).add ( " for " ).number ( exposure_shown ( shown [ i ] ) ).get ( ) );

	}

	gpu::device_close ( on );

}

void tests::exposure_leaves_out_the_brightest_part ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	exposure_case one;

	one.eye.automatic = true;
	one.eye.low_share = 0.0f;
	one.light [ 0 ] = 0.05f;
	one.ball = 0.8f;

	int32_t without = exposure_corner ( report, on, one );

	one.eye.high_share = 1.0f;

	int32_t with = exposure_corner ( report, on, one );

	gpu::device_close ( on );

	stock::writer said;

	said.add ( "a lamp over less than a tenth of the picture leaves the wall at middle gray, " ).number ( without ).add ( ", and darkens it when all of the picture counts, " ).number ( with );
	report.expect ( stock::abs ( without - 118 ) <= 1 && with > 0 && with < 112, said.get ( ) );

}

void tests::exposure_moves_at_its_own_speed ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	exposure_case one;

	one.eye.automatic = true;
	one.eye.darken = 2.0f;
	one.eye.brighten = 1.0f;
	one.steps = 2;
	one.light [ 1 ] = 0.72f;
	one.times [ 0 ] = 1.0;
	one.times [ 1 ] = 1.5;

	int32_t darker = exposure_corner ( report, on, one );

	one.light [ 1 ] = 0.045f;

	int32_t lighter = exposure_corner ( report, on, one );

	one.times [ 1 ] = 1.0;

	int32_t paused = exposure_corner ( report, on, one );

	one.times [ 1 ] = 0.0;

	int32_t still = exposure_corner ( report, on, one );

	gpu::device_close ( on );

	stock::writer said;

	said.add ( "half a second after the light grows by two stops the view has closed by 1.264 of them, showing 149: " ).number ( darker );
	report.expect ( stock::abs ( darker - 149 ) <= 1, said.get ( ) );
	said = stock::writer ( );
	said.add ( "and at half the speed it has opened by 0.787 of two stops, showing 79: " ).number ( lighter );
	report.expect ( stock::abs ( lighter - 79 ) <= 1, said.get ( ) );
	said = stock::writer ( );
	said.add ( "with the time standing still it holds, showing 60, and before the game runs it settles at once, showing 118: " ).number ( paused ).add ( " and " ).number ( still );
	report.expect ( stock::abs ( paused - 60 ) <= 1 && stock::abs ( still - 118 ) <= 1, said.get ( ) );

}

void tests::exposure_lifts_and_holds_areas ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	exposure_case one;

	one.eye.shadows = 0.5f;
	one.eye.highlights = 0.5f;
	one.light [ 0 ] = 0.01125f;

	int32_t dark = exposure_corner ( report, on, one );

	one.light [ 0 ] = 2.88f;

	int32_t bright = exposure_corner ( report, on, one );

	one.eye.highlights = 0.0f;

	int32_t alone = exposure_corner ( report, on, one );

	gpu::device_close ( on );

	stock::writer said;

	said.add ( "half of the way back from four stops below and above middle gray shows 60 and 221: " ).number ( dark ).add ( " and " ).number ( bright );
	report.expect ( stock::abs ( dark - 60 ) <= 1 && stock::abs ( bright - 221 ) <= 1 && alone == 255, said.get ( ) );

}

void tests::exposure_follows_edges ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	exposure_case one;
	stock::list < uint8_t > pixels;

	one.eye.shadows = 0.6f;
	one.eye.highlights = 0.6f;
	one.light [ 0 ] = 0.02f;
	one.ball = 1.4f;

	bool drawn = exposure_draw ( report, on, one, pixels );

	gpu::device_close ( on );

	if ( !drawn )
		return;

	const uint8_t* row = pixels.data ( ) + EXPOSURE_TEST_SIZE / 2 * EXPOSURE_TEST_SIZE * 4;
	int32_t edge = 0;

	while ( edge < EXPOSURE_TEST_SIZE / 2 && stock::abs ( row [ edge * 4 ] - row [ 0 ] ) <= 3 )
		edge++;

	int32_t wall = exposure_shown ( 0.02f * stock::pow ( 9.0f, 0.6f ) );
	stock::writer said;

	said.add ( "a dark wall is lifted evenly up to the edge of a bright ball at pixel " ).number ( edge ).add ( ": " ).number ( row [ 0 ] ).add ( " far from it and " ).number ( row [ ( edge - 1 ) * 4 ] ).add ( " beside it, for " ).number ( wall );
	report.expect ( edge >= 16 && edge <= 21 && stock::abs ( row [ 0 ] - wall ) <= 1 && row [ ( edge + 2 ) * 4 ] > row [ 0 ] + 60, said.get ( ) );

}

void tests::exposure_leaves_no_streaks ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	exposure_case one;
	stock::list < uint8_t > pixels;

	one.eye.shadows = 0.6f;
	one.eye.highlights = 0.6f;
	one.light [ 0 ] = 0.18f;
	one.post = 0.3f;

	bool drawn = exposure_draw ( report, on, one, pixels );

	gpu::device_close ( on );

	if ( !drawn )
		return;

	int32_t half = EXPOSURE_TEST_SIZE / 2;
	int32_t post = pixels [ ( half / 2 * EXPOSURE_TEST_SIZE + half ) * 4 ];
	int32_t least = 255;
	int32_t most = 0;

	for ( int32_t y = half + 2; y < EXPOSURE_TEST_SIZE; y++ ) {

		for ( int32_t x = 0; x < EXPOSURE_TEST_SIZE; x++ ) {

			int32_t shown = pixels [ ( y * EXPOSURE_TEST_SIZE + x ) * 4 ];

			least = stock::min ( least, shown );
			most = stock::max ( most, shown );

		}

	}

	stock::writer said;

	said.add ( "under a dark post, itself " ).number ( post ).add ( ", an even wall stays even: " ).number ( least ).add ( " to " ).number ( most );
	report.expect ( post < 100 && least >= 116 && most <= 120, said.get ( ) );

}

void tests::exposure_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;
	exposure_case one;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > pixels;
	int32_t worst = 0;
	int32_t apart = 0;

	one.eye.automatic = true;
	one.eye.shadows = 0.5f;
	one.eye.highlights = 0.5f;
	one.light [ 0 ] = 0.03f;
	one.light [ 1 ] = 0.3f;
	one.times [ 0 ] = 1.0;
	one.times [ 1 ] = 1.25;
	one.steps = 2;
	one.ball = 1.2f;

	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && exposure_draw ( report, on, one, plain );

	gpu::device_close ( on );

	if ( !drawn || !gpu_begin ( "exposure_matches_on_the_graphics_card", report, session ) )
		return;

	drawn = exposure_draw ( report, session.device, one, pixels );
	gpu_end ( session );

	for ( int32_t i = 0; drawn && i < plain.count ( ); i++ ) {

		int32_t off = stock::abs ( static_cast < int32_t > ( plain [ i ] ) - static_cast < int32_t > ( pixels [ i ] ) );

		worst = stock::max ( worst, off );
		apart += off > 2 ? 1 : 0;

	}

	stock::writer said;

	said.add ( "automatic and local exposure give the same picture on the graphics card: " ).number ( apart ).add ( " of " ).number ( plain.count ( ) ).add ( " values more than 2 apart, the worst by " ).number ( worst );
	report.expect ( drawn && apart < plain.count ( ) / 200, said.get ( ) );

}

void tests::exposure_comes_from_the_camera ( check& report ) {

	world::world game;
	lathe::camera_3d lens;
	lathe::exposure_3d look;
	play::drawing_eye eye;

	world::world_start ( game );

	world::entity camera = world::world_create ( game );
	double at [ 3 ] = { 0.0, 0.0, 5.0 };

	stock::bytes_copy ( world::world_add ( game, camera, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lathe::camera_3d ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && !eye.post.eye.automatic, "a camera without exposure_3d keeps its exposure" );

	uint8_t* cell = world::world_add ( game, camera, game.types.exposure_3d );

	report.expect ( cell [ 0 ] == 1 && stock::bytes_equal ( cell + 4, &look.least, sizeof ( lathe::exposure_3d ) - 4 ), "a new exposure_3d holds the values the game header gives it" );
	look.most = -20.0f;
	look.shadows = 3.0f;
	stock::bytes_copy ( cell, &look, sizeof ( lathe::exposure_3d ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.eye.automatic && eye.post.eye.least == -4.0f && eye.post.eye.most == -4.0f && eye.post.eye.shadows == 1.0f, "with it the view uses its values, held in range" );

}

void tests::exposure_tests ( suite& into ) {

	into.add ( "exposure_brings_any_light_to_middle_gray", exposure_brings_any_light_to_middle_gray );
	into.add ( "exposure_keeps_nights_dark_and_deserts_bright", exposure_keeps_nights_dark_and_deserts_bright );
	into.add ( "exposure_leaves_out_the_brightest_part", exposure_leaves_out_the_brightest_part );
	into.add ( "exposure_moves_at_its_own_speed", exposure_moves_at_its_own_speed );
	into.add ( "exposure_lifts_and_holds_areas", exposure_lifts_and_holds_areas );
	into.add ( "exposure_follows_edges", exposure_follows_edges );
	into.add ( "exposure_leaves_no_streaks", exposure_leaves_no_streaks );
	into.add ( "exposure_matches_on_the_graphics_card", exposure_matches_on_the_graphics_card );
	into.add ( "exposure_comes_from_the_camera", exposure_comes_from_the_camera );

}