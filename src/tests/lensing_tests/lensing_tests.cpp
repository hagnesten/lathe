#include "tests/lensing_tests/lensing_tests.h"
#include "tests/focusing_tests/focusing_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "graphics/lensing/lensing.h"
#include "gpu/formats/formats.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

double tests::lensing_covered ( double offset ) {

	float at = stock::clamp ( static_cast < float > ( offset ), -1.0f, 1.0f );
	float flat = stock::sqrt ( 1.0f - at * at );

	return static_cast < double > ( 0.5f + ( at * flat + stock::atan2 ( at, flat ) ) / stock::pi_float );

}

void tests::lensing_keeps_the_plane_in_focus_in_place ( check& report ) {

	const stock::vector3 eye = { 1.0f, 2.0f, 3.0f };
	const stock::vector3 toward = { 2.0f, 1.5f, -4.0f };
	stock::vector3 ahead = stock::normalize ( toward - eye );
	stock::vector3 right = stock::normalize ( stock::cross ( ahead, { 0.0f, 1.0f, 0.0f } ) );
	stock::vector3 up = stock::cross ( right, ahead );
	stock::matrix4 both = stock::perspective ( 0.5f, 1.5f, 0.1f, 100.0f ) * stock::look_at ( eye, toward, { 0.0f, 1.0f, 0.0f } );
	graphics::focus_settings focus;
	float high = 1.0f / stock::tan ( 0.25f );
	float worst = 0.0f;
	float apart = 0.0f;
	float lens = 0.0f;
	float whole [ 16 ];
	const float depths [ 2 ] = { 5.0f, 10.0f };

	focus.scale = 0.2f;
	focus.distance = 5.0f;
	stock::bytes_copy ( whole, &both, 64 );

	for ( int32_t i = 1; i < 9; i++ ) {

		stock::vector2 place = graphics::lensing_place ( i, 9, 0 );
		float shifted [ 16 ];
		stock::matrix4 moved;
		stock::vector3 seen;

		graphics::lensing_shift ( focus, place, whole, &eye.x, shifted, &seen.x );
		stock::bytes_copy ( &moved, shifted, 64 );
		lens = stock::max ( lens, stock::length ( seen - eye - ( right * place.x + up * place.y ) * ( 0.4f / high ) ) );

		for ( float deep : depths ) {

			stock::vector3 point = eye + ahead * deep + right * 0.7f + up * -0.3f;
			stock::vector4 before = both * stock::vector4 { point.x, point.y, point.z, 1.0f };
			stock::vector4 after = moved * stock::vector4 { point.x, point.y, point.z, 1.0f };
			float across = ( after.x / after.w - before.x / before.w ) * 1.5f * 0.5f;
			float along = ( after.y / after.w - before.y / before.w ) * 0.5f;
			float by = deep == 5.0f ? 0.0f : 0.2f * ( 1.0f / 5.0f - 1.0f / 10.0f );
			float& kept = deep == 5.0f ? worst : apart;

			kept = stock::max ( kept, stock::abs ( across - place.x * by ) + stock::abs ( along - place.y * by ) );

		}

	}

	report.expect ( lens < 0.00001f, "views are drawn from a disc as wide as the lens, flat to the picture" );
	report.expect ( worst < 0.0001f, stock::writer ( ).add ( "a point 5 m away, where the lens is focused, stays within " ).real ( worst ).add ( " of the picture's height" ).get ( ) );
	report.expect ( apart < 0.0001f, stock::writer ( ).add ( "and one 10 m away moves by a tenth of the lens's scale, off by " ).real ( apart ).get ( ) );

}

void tests::lensing_shows_what_a_near_thing_hides ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && focusing_begin ( report, one ) ) {

		focusing_place ( one.items [ 0 ], 0.0f, 0.0f, 4.0f, 4.0f );
		one.items.push ( materials_pane ( "red.material", 1.0f, 0.0f ) );
		focusing_place ( one.items [ 1 ], -1.0f, 1.505f, 2.0f, 4.0f );
		one.focus.scale = 0.5625f;
		one.focus.samples = LENSING_MOST;

		if ( materials_draw ( report, on, one, pixels ) ) {

			for ( int32_t off = -9; off <= 9; off += 3 ) {

				double open = 1.0 - lensing_covered ( ( static_cast < double > ( off ) + 0.5 ) / -12.0 );
				double wanted = 1.0 - open * ( 1.0 - 0.214 );
				double shown = focusing_light ( pixels, MATERIALS_TEST_SIZE / 2 + off, MATERIALS_TEST_SIZE / 2 );

				report.expect ( stock::abs ( shown - wanted ) < 0.04, stock::writer ( ).number ( off ).add ( " pixels from the edge of a near pane " ).fixed ( shown, 3 ).add ( " shows, where the lens sees " ).fixed ( open, 3 ).add ( " of the wall behind: " ).fixed ( wanted, 3 ).get ( ) );

			}

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::lensing_spreads_far_lights_into_discs ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t size = 128;
	const int32_t middle = size / 2;

	if ( gpu::device_valid ( on ) && focusing_begin ( report, one ) ) {

		double sums [ 2 ] = { };
		double outside = 0.0;

		one.size = size;
		one.items [ 0 ].material = stock::name ( "red.material" );
		focusing_place ( one.items [ 0 ], 0.0f, -3.0f, 0.125f, 0.125f );
		one.focus.samples = LENSING_MOST;

		for ( int32_t turn = 0; turn < 2; turn++ ) {

			one.focus.scale = turn == 1 ? 0.5625f : 0.0f;

			if ( !materials_draw ( report, on, one, pixels ) )
				break;

			for ( int32_t i = 0; i < size * size; i++ ) {

				double light = static_cast < double > ( gpu::format_srgb_decode ( static_cast < float > ( pixels [ i * 4 ] ) / 255.0f ) );
				int32_t x = i % size - middle;
				int32_t y = i / size - middle;

				sums [ turn ] += light;

				if ( turn == 1 && x * x + y * y > 16 * 16 )
					outside += light;

			}

		}

		report.expect ( stock::abs ( sums [ 1 ] / stock::max ( sums [ 0 ], 0.001 ) - 1.0 ) < 0.05, stock::writer ( ).add ( "a light out of focus gives as much light in all as in focus: " ).fixed ( sums [ 1 ], 2 ).add ( " against " ).fixed ( sums [ 0 ], 2 ).get ( ) );
		report.expect ( outside < sums [ 1 ] * 0.001, stock::writer ( ).add ( "all of it on a disc 12 pixels to each side, with the light's own width: " ).fixed ( outside, 4 ).add ( " lies outside" ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::lensing_comes_from_the_component ( check& report ) {

	world::world game;
	play::drawing_eye eye;
	lathe::camera_3d lens;
	lathe::focus_3d focus;

	world::world_start ( game );

	world::entity camera = world::world_create ( game );

	focus.lens_samples = 4000;
	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lens ) );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.focus_3d ), &focus, sizeof ( focus ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.focus.samples == LENSING_MOST && graphics::lensing_wanted ( eye.post.focus ), "lens_samples counts up to 128" );
	eye.post.focus.samples = 1;
	report.expect ( !graphics::lensing_wanted ( eye.post.focus ), "and one sample is no lens" );

}

void tests::lensing_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && focusing_begin ( report, one );

	if ( drawn ) {

		one.items.push ( materials_pane ( "red.material", 1.0f, 0.0f ) );
		focusing_place ( one.items [ 1 ], -1.0f, 1.5f, 1.6f, 4.0f );
		one.items.push ( materials_pane ( "red.material", 0.4f, -3.0f ) );
		focusing_place ( one.items [ 2 ], 1.2f, -3.0f, 0.4f, 0.4f );
		one.focus.scale = 0.28125f;
		one.focus.blades = 6;
		one.focus.samples = 32;
		drawn = materials_draw ( report, on, one, pixels [ 0 ] );

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "lensing_matches_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i++ )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 3 ? 1 : 0;

		report.expect ( drawn && off <= pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "a view through 32 points of the lens is within 3 of 255 of the processor's in all but " ).number ( off ).add ( " of 16384 values" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::lensing_tests ( suite& into ) {

	into.add ( "lensing_keeps_the_plane_in_focus_in_place", lensing_keeps_the_plane_in_focus_in_place );
	into.add ( "lensing_shows_what_a_near_thing_hides", lensing_shows_what_a_near_thing_hides );
	into.add ( "lensing_spreads_far_lights_into_discs", lensing_spreads_far_lights_into_discs );
	into.add ( "lensing_comes_from_the_component", lensing_comes_from_the_component );
	into.add ( "lensing_matches_on_the_graphics_card", lensing_matches_on_the_graphics_card );

}