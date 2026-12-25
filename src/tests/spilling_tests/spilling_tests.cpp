#include "tests/spilling_tests/spilling_tests.h"
#include "tests/creases_tests/creases_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "image/transfer/transfer.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::spilling_begin ( check& report, materials_case& one ) {

	if ( !creases_begin ( report, one ) )
		return false;

	graphics::mesh_item wall = materials_pane ( "wall.material", 1.0f, 0.0f );
	stock::matrix4 place = stock::translation ( { 0.605f, 0.0f, 0.5f } ) * stock::scaling ( { 0.01f, 40.0f, 1.0f } );

	stock::bytes_copy ( wall.model, &place, 64 );
	one.items.push ( wall );
	one.spill.strength = 1.0f;
	one.spill.rays = 1.0f;

	for ( int32_t c = 0; c < 3; c++ )
		one.light.ambient [ c ] = 0.0f;

	return report.expect ( materials_write ( one, "wall.material", "lathe material 1\ncolor 0.0 0.0 0.0 1.0\nrough 1.0\nglow 1.0 0.0 0.0 1.0\n" ), "a long glowing wall beside the ground is written" );

}

double tests::spilling_at ( const stock::list < uint8_t >& pixels, int32_t x, int32_t channel ) {

	double sum = 0.0;

	for ( int32_t y = MATERIALS_TEST_SIZE / 2 - 8; y < MATERIALS_TEST_SIZE / 2 + 8; y++ )
		sum += image::srgb_to_linear ( pixels [ ( y * MATERIALS_TEST_SIZE + x ) * 4 + channel ] / 255.0 ) / 16.0;

	return sum;

}

void tests::spilling_wall_throws_what_the_ground_sees ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t columns [ 4 ] = { 48, 40, 28, 12 };

	if ( gpu::device_valid ( on ) && spilling_begin ( report, one ) && materials_draw ( report, on, one, pixels, 24 ) )
		for ( int32_t x : columns ) {

			double gap = 0.6 - ( static_cast < double > ( x ) + 0.5 - 32.0 ) / 32.0;
			double expected = 0.5 * ( 1.0 - gap / stock::sqrt ( gap * gap + 1.0 ) );
			double found = spilling_at ( pixels, x, 0 );

			report.expect ( stock::abs ( found - expected * 0.96 ) < 0.04 && spilling_at ( pixels, x, 1 ) < 0.005, stock::writer ( ).add ( "a long wall 1 m tall that glows red throws " ).fixed ( found, 3 ).add ( " of it on white ground " ).fixed ( gap, 2 ).add ( " m away, where it fills " ).fixed ( expected, 3 ).add ( " of what the ground sees" ).get ( ) );

		}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::spilling_lid_hides_the_sky ( check& report ) {

	materials_case one;
	stock::list < uint8_t > open;
	stock::list < uint8_t > under;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && spilling_begin ( report, one ) && materials_write ( one, "wall.material", "lathe material 1\ncolor 0.0 0.0 0.0 1.0\nrough 1.0\n" ) ) {

		graphics::mesh_item lid = materials_pane ( "wall.material", 40.0f, 4.0f );

		for ( int32_t c = 0; c < 3; c++ )
			one.light.ambient [ c ] = 0.5f;

		stock::matrix4 away = stock::translation ( { 90.0f, 0.0f, 0.0f } );

		stock::bytes_copy ( one.items [ 1 ].model, &away, 64 );

		if ( materials_draw ( report, on, one, open, 24 ) ) {

			one.items.push ( lid );

			if ( materials_draw ( report, on, one, under, 24 ) )
				report.expect ( spilling_at ( open, 32, 1 ) > 0.15 && spilling_at ( under, 32, 1 ) < spilling_at ( open, 32, 1 ) * 0.1, stock::writer ( ).add ( "open ground takes " ).fixed ( spilling_at ( open, 32, 1 ), 3 ).add ( " from the sky, and under a wide black lid 4 m up " ).fixed ( spilling_at ( under, 32, 1 ), 3 ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::spilling_follows_what_moves ( check& report ) {

	const int32_t frames = 25;
	materials_case one;
	stock::list < uint8_t > moved;
	stock::list < uint8_t > still;
	gpu::device on = reference_device_open ( report );
	bool fine = gpu::device_valid ( on ) && spilling_begin ( report, one );

	if ( fine ) {

		stock::swap ( one.items [ 0 ], one.items [ 1 ] );
		one.slide = 0.04f;
		one.items [ 0 ].model [ 12 ] = -0.4f;
		fine = materials_draw ( report, on, one, moved, frames );
		one.slide = 0.0f;
		fine = fine && materials_draw ( report, on, one, still, frames );

	}

	double worst = 0.0;
	double least = 0.0;

	for ( int32_t x = 0; fine && x < MATERIALS_TEST_SIZE / 2 + 12; x++ ) {

		double more = spilling_at ( moved, x, 0 ) - spilling_at ( still, x, 0 );

		worst = stock::max ( worst, more );
		least = stock::min ( least, more );

	}

	report.expect ( fine && worst < 0.1 && least > -0.1, stock::writer ( ).add ( "a glowing wall that crosses the ground a pixel a frame leaves at most " ).fixed ( worst, 3 ).add ( " of its light behind it, and the ground lacks at most " ).fixed ( -least, 3 ).get ( ) );
	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::spilling_comes_from_the_component ( check& report ) {

	world::world game;
	play::drawing_eye eye;

	world::world_start ( game );

	world::entity camera = world::world_create ( game );
	const double place [ 3 ] = { 0.0, 1.0, 4.0 };
	lathe::camera_3d lens;
	lathe::spill_3d spill;

	stock::bytes_copy ( world::world_add ( game, camera, game.types.position ), place, 24 );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lens ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.spill.strength == 0.0f, "a camera without spill_3d gathers no light" );
	spill.strength = 9.0f;
	spill.rays = 0.75f;
	spill.reach = 80.0f;
	stock::bytes_copy ( world::world_add ( game, camera, game.types.spill_3d ), &spill, sizeof ( spill ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.spill.strength == 4.0f && eye.post.spill.rays == 0.75f && eye.post.spill.reach == 80.0f, "one with it takes its numbers, and a strength held to 4" );

}

void tests::spilling_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];

	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && spilling_begin ( report, one ) && materials_draw ( report, on, one, pixels [ 0 ], 6 );

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "spilling_matches_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;
		bool traces = gpu::device_features ( session.device ).ray_tracing;

		drawn = !traces || materials_draw ( report, session.device, one, pixels [ 1 ], 6 );
		gpu_end ( session );

		for ( int32_t i = 0; traces && drawn && i < pixels [ 0 ].count ( ); i += 4 )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 6 ? 1 : 0;

		report.expect ( drawn && off <= MATERIALS_TEST_SIZE * MATERIALS_TEST_SIZE / 50, stock::writer ( ).add ( "spilled light is within 6 of 255 of the processor's in all but " ).number ( off ).add ( " of 4096 pixels" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::spilling_tests ( suite& into ) {

	into.add ( "spilling_wall_throws_what_the_ground_sees", spilling_wall_throws_what_the_ground_sees );
	into.add ( "spilling_lid_hides_the_sky", spilling_lid_hides_the_sky );
	into.add ( "spilling_follows_what_moves", spilling_follows_what_moves );
	into.add ( "spilling_comes_from_the_component", spilling_comes_from_the_component );
	into.add ( "spilling_matches_on_the_graphics_card", spilling_matches_on_the_graphics_card );

}