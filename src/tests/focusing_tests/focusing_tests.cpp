#include "tests/focusing_tests/focusing_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "graphics/focusing/focusing.h"
#include "gpu/formats/formats.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"

bool tests::focusing_begin ( check& report, materials_case& one ) {

	if ( !materials_begin ( report, one ) )
		return false;

	one.light.output = MESH_OUTPUT_LIT;
	one.focus.distance = 3.0f;
	one.focus.most = 0.1f;
	one.items.push ( materials_pane ( "gray.material", 1.0f, 0.0f ) );

	for ( int32_t c = 0; c < 3; c++ )
		one.light.sun_color [ c ] = 0.0f;

	return report.expect ( materials_write ( one, "gray.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\nglow 0.5 0.5 0.5 1\nglow_strength 1\n" ) && materials_write ( one, "red.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\nglow 1 0 0 1\nglow_strength 1\n" ), "a gray and a red light are written" );

}

void tests::focusing_place ( graphics::mesh_item& pane, float x, float away, float wide, float high ) {

	stock::matrix4 place = stock::translation ( { x, 0.0f, away } ) * stock::scaling ( { wide, high, 0.01f } );

	stock::bytes_copy ( pane.model, &place, 64 );

}

double tests::focusing_light ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y ) {

	return static_cast < double > ( gpu::format_srgb_decode ( static_cast < float > ( pixels [ ( y * MATERIALS_TEST_SIZE + x ) * 4 ] ) / 255.0f ) );

}

void tests::focusing_blurs_as_a_lens_does ( check& report ) {

	float share = graphics::focusing_scale ( 26.9915f, 2.0f, 2.0f ) * 0.5f;

	report.expect ( stock::abs ( share - 0.013355f ) < 0.00002f, "a 50 mm lens at f/2 focused at 2 m spreads a point far away over 0.641 mm of a film 24 mm high, 1.34% of the picture to each side" );
	report.expect ( stock::abs ( graphics::focusing_scale ( 26.9915f, 4.0f, 2.0f ) - share ) < 0.00002f, "at f/4 half as wide" );

}

void tests::focusing_leaves_what_is_in_focus ( check& report ) {

	materials_case one;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && focusing_begin ( report, one ) ) {

		one.items.push ( materials_pane ( "red.material", 0.3f, 0.02f ) );

		if ( materials_draw ( report, on, one, plain ) ) {

			int32_t worst = 0;

			one.focus.scale = 0.5f;

			if ( materials_draw ( report, on, one, pixels ) )
				for ( int32_t y = 18; y < 46; y++ )
					for ( int32_t x = 18; x < 46; x++ )
						worst = stock::max ( worst, stock::abs ( pixels [ ( y * MATERIALS_TEST_SIZE + x ) * 4 + 1 ] - plain [ ( y * MATERIALS_TEST_SIZE + x ) * 4 + 1 ] ) );

			report.expect ( worst <= 1, stock::writer ( ).add ( "two panes where the lens is focused stay as sharp as without it, at most " ).number ( worst ).add ( " of 255 apart" ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

double tests::focusing_light_about ( const stock::list < uint8_t >& pixels, int32_t size, int32_t x, int32_t y ) {

	double sum = 0.0;

	for ( int32_t i = 0; i < 36; i++ )
		sum += static_cast < double > ( gpu::format_srgb_decode ( static_cast < float > ( pixels [ ( ( y + i / 6 - 3 ) * size + x + i % 6 - 3 ) * 4 ] ) / 255.0f ) );

	return sum / 36.0;

}

void tests::focusing_spreads_far_lights_into_discs ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t size = 256;
	const int32_t middle = size / 2;

	if ( gpu::device_valid ( on ) && focusing_begin ( report, one ) ) {

		double sums [ 2 ] = { };

		one.size = size;
		one.items [ 0 ].material = stock::name ( "red.material" );
		focusing_place ( one.items [ 0 ], 0.0f, -3.0f, 0.125f, 0.125f );

		for ( int32_t turn = 0; turn < 2; turn++ ) {

			one.focus.scale = turn == 1 ? 0.5625f : 0.0f;

			if ( !materials_draw ( report, on, one, pixels ) )
				break;

			for ( int32_t i = 0; i < size * size; i++ )
				sums [ turn ] += static_cast < double > ( gpu::format_srgb_decode ( static_cast < float > ( pixels [ i * 4 ] ) / 255.0f ) );

		}

		double right = focusing_light_about ( pixels, size, middle + 20, middle );
		double aslant = focusing_light_about ( pixels, size, middle + 14, middle + 14 );

		report.expect ( stock::abs ( sums [ 1 ] / stock::max ( sums [ 0 ], 0.001 ) - 1.0 ) < 0.12, stock::writer ( ).add ( "a light out of focus gives as much light in all as in focus: " ).fixed ( sums [ 1 ], 2 ).add ( " against " ).fixed ( sums [ 0 ], 2 ).get ( ) );
		report.expect ( focusing_light_about ( pixels, size, middle + 34, middle ) < 0.002, "spread over no more than a disc 24 pixels to each side" );
		report.expect ( right > 0.02 && stock::abs ( right / stock::max ( aslant, 0.001 ) - 1.0 ) < 0.25, stock::writer ( ).add ( "round: 20 pixels to the right and 20 pixels aslant it is as bright, " ).fixed ( right, 4 ).add ( " and " ).fixed ( aslant, 4 ).get ( ) );
		one.focus.blades = 4;

		if ( materials_draw ( report, on, one, pixels ) ) {

			right = focusing_light_about ( pixels, size, middle + 20, middle );
			aslant = focusing_light_about ( pixels, size, middle + 16, middle + 16 );
			report.expect ( right > aslant * 2.0, stock::writer ( ).add ( "with four blades it has a corner to the right and a side aslant, " ).fixed ( right, 4 ).add ( " and " ).fixed ( aslant, 4 ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::focusing_softens_what_is_near_over_what_is_sharp ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && focusing_begin ( report, one ) ) {

		focusing_place ( one.items [ 0 ], 0.0f, 0.0f, 4.0f, 4.0f );
		one.items.push ( materials_pane ( "red.material", 1.0f, 0.0f ) );
		focusing_place ( one.items [ 1 ], -1.0f, 1.5f, 2.0f, 4.0f );
		one.focus.scale = 0.28125f;

		if ( materials_draw ( report, on, one, pixels ) ) {

			double wall = focusing_light ( pixels, middle + 12, middle );
			double inside = focusing_light ( pixels, middle - 12, middle );
			double edge = ( focusing_light ( pixels, middle - 1, middle ) + focusing_light ( pixels, middle, middle ) ) * 0.5;
			double past = focusing_light ( pixels, middle + 3, middle );

			report.expect ( stock::abs ( wall - 0.214 ) < 0.004 && stock::abs ( inside - 1.0 ) < 0.02, stock::writer ( ).add ( "12 pixels from the edge of a near pane the wall behind and the pane are whole: " ).fixed ( wall, 3 ).add ( " and " ).fixed ( inside, 3 ).get ( ) );
			report.expect ( stock::abs ( edge - 0.607 ) < 0.08, stock::writer ( ).add ( "at its edge it covers half of the wall: " ).fixed ( edge, 3 ).get ( ) );
			report.expect ( past > 0.26 && past < 0.5, stock::writer ( ).add ( "and it reaches over the sharp wall beside it: " ).fixed ( past, 3 ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::focusing_softens_what_is_near_over_what_is_less_near ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && focusing_begin ( report, one ) ) {

		focusing_place ( one.items [ 0 ], 0.0f, 0.0f, 4.0f, 4.0f );
		one.items.push ( materials_pane ( "red.material", 1.0f, 0.0f ) );
		focusing_place ( one.items [ 1 ], -1.0f, 1.5f, 2.0f, 4.0f );
		one.focus.distance = 3.545f;
		one.focus.scale = 0.2436f;

		if ( materials_draw ( report, on, one, pixels ) ) {

			double wall = focusing_light ( pixels, middle + 12, middle );
			double inside = focusing_light ( pixels, middle - 12, middle );
			double within = focusing_light ( pixels, middle - 3, middle );
			double past = focusing_light ( pixels, middle + 2, middle );

			report.expect ( stock::abs ( wall - 0.214 ) < 0.01 && stock::abs ( inside - 1.0 ) < 0.02, stock::writer ( ).add ( "12 pixels from the edge of a near pane a wall that is itself too near and the pane are whole: " ).fixed ( wall, 3 ).add ( " and " ).fixed ( inside, 3 ).get ( ) );
			report.expect ( stock::abs ( within - 0.846 ) < 0.08, stock::writer ( ).add ( "3 pixels inside its edge a fifth of the wall shows through a disc 6 pixels to each side, 0.846: " ).fixed ( within, 3 ).get ( ) );
			report.expect ( past > 0.26 && past < 0.6, stock::writer ( ).add ( "and just outside the pane reaches over the wall: " ).fixed ( past, 3 ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::focusing_comes_from_the_component ( check& report ) {

	world::world game;
	play::drawing_eye eye;
	lathe::camera_3d lens;
	lathe::photo_3d photo;
	lathe::focus_3d focus;

	world::world_start ( game );

	world::entity camera = world::world_create ( game );
	world::entity seen = world::world_create ( game );
	const double places [ 2 ] [ 3 ] = { { 0.0, 1.0, 4.0 }, { 3.0, 1.0, -1.0 } };

	lens.field_y = 40.0f;
	stock::bytes_copy ( world::world_add ( game, camera, game.types.position ), places [ 0 ], 24 );
	stock::bytes_copy ( world::world_add ( game, seen, game.types.position ), places [ 1 ], 24 );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lens ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.focus.scale == 0.0f, "a camera without focus_3d is sharp everywhere" );
	focus.distance = 2.0f;
	focus.most = 0.5f;
	focus.blades = 2;
	stock::bytes_copy ( world::world_add ( game, camera, game.types.focus_3d ), &focus, sizeof ( focus ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.focus.distance == 2.0f && eye.post.focus.most == 0.1f && eye.post.focus.blades == 0 && eye.post.focus.scale == graphics::focusing_scale ( 40.0f, 4.0f, 2.0f ), "one with it is focused 2 m away through a lens at f/4" );
	photo.aperture = 1.4f;
	stock::bytes_copy ( world::world_add ( game, camera, game.types.photo_3d ), &photo, sizeof ( photo ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.focus.scale == graphics::focusing_scale ( 40.0f, 1.4f, 2.0f ), "photo_3d opens the lens" );
	focus.target = { seen.index, seen.generation };
	world::cells_write ( game, camera, game.types.focus_3d, focus );
	report.expect ( play::drawing_find_eye ( game, eye ) && stock::abs ( eye.post.focus.distance - 5.0f ) < 0.0001f, "with a target it follows how far ahead that is, 5 m, wherever it stands across the picture" );

}

void tests::focusing_matches_on_the_graphics_card ( check& report ) {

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
		drawn = materials_draw ( report, on, one, pixels [ 0 ] );

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "focusing_matches_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i++ )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 3 ? 1 : 0;

		report.expect ( drawn && off <= pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "a picture with near and far blur is within 3 of 255 of the processor's in all but " ).number ( off ).add ( " of 16384 values" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::focusing_tests ( suite& into ) {

	into.add ( "focusing_blurs_as_a_lens_does", focusing_blurs_as_a_lens_does );
	into.add ( "focusing_leaves_what_is_in_focus", focusing_leaves_what_is_in_focus );
	into.add ( "focusing_spreads_far_lights_into_discs", focusing_spreads_far_lights_into_discs );
	into.add ( "focusing_softens_what_is_near_over_what_is_sharp", focusing_softens_what_is_near_over_what_is_sharp );
	into.add ( "focusing_softens_what_is_near_over_what_is_less_near", focusing_softens_what_is_near_over_what_is_less_near );
	into.add ( "focusing_comes_from_the_component", focusing_comes_from_the_component );
	into.add ( "focusing_matches_on_the_graphics_card", focusing_matches_on_the_graphics_card );

}