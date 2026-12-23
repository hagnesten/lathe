#include "tests/scaling_tests/scaling_tests.h"
#include "tests/focusing_tests/focusing_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"

void tests::scaling_frames ( scaling_run& run, int32_t count ) {

	run.changes = 0;
	run.late = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t frame = run.spent.count ( ) + 1;

		if ( frame > 2 && graphics::scaling_step ( run.eye, run.settings, static_cast < uint64_t > ( frame - 2 ), run.spent [ frame - 3 ] * 0.001 ) ) {

			run.eye.changed = static_cast < uint64_t > ( frame - 1 );
			run.changes++;

		}

		float scale = graphics::scaling_of ( run.settings, run.eye.steps );

		run.spent.push ( run.still + run.drawn * static_cast < double > ( scale * scale ) );
		run.late += run.spent.back ( ) > 1000.0 / static_cast < double > ( run.settings.rate ) ? 1 : 0;

	}

}

void tests::scaling_holds_a_rate ( check& report ) {

	scaling_run run;

	run.settings.rate = 60.0f;
	scaling_frames ( run, 300 );
	report.expect ( stock::abs ( graphics::scaling_of ( run.settings, run.eye.steps ) - 0.8f ) < 0.001f && run.changes == 1, stock::writer ( ).add ( "21.5 ms of drawing go under a sixtieth of a second at 0.8 of the size, in one change: " ).number ( run.changes ).get ( ) );
	report.expect ( run.late == 3, stock::writer ( ).add ( "after as many late frames as it takes to measure two: " ).number ( run.late ).get ( ) );
	run.drawn = 8.0;
	scaling_frames ( run, 300 );
	report.expect ( run.eye.steps == 0 && run.changes == 4 && run.late == 0, stock::writer ( ).add ( "a lighter scene grows back to the whole size a step at a time, never late: " ).number ( run.changes ).add ( " steps" ).get ( ) );
	run.drawn = 90.0;
	scaling_frames ( run, 300 );
	report.expect ( graphics::scaling_of ( run.settings, run.eye.steps ) == 0.5f && run.changes == 1, "one too heavy for any size goes to the smallest allowed and stays" );
	run.drawn = 14.5;
	scaling_frames ( run, 1000 );
	scaling_frames ( run, 1000 );
	report.expect ( run.changes == 0 && run.late == 0, "a scene just under the limit does not swing between two sizes" );

}

void tests::scaling_ignores_one_slow_frame ( check& report ) {

	scaling_run run;

	run.settings.rate = 60.0f;
	run.drawn = 10.0;
	scaling_frames ( run, 20 );
	run.spent [ 19 ] = 60.0;
	scaling_frames ( run, 20 );
	report.expect ( run.changes == 0, "a single slow frame, such as one that loads a model, changes nothing" );

}

void tests::scaling_draws_fewer_pixels ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && focusing_begin ( report, one ) ) {

		int32_t worst = 0;

		one.scaling.scale = 0.75f;

		if ( materials_draw ( report, on, one, pixels ) )
			for ( int32_t i = 0; i < 100; i++ )
				worst = stock::max ( worst, stock::abs ( pixels [ ( ( 27 + i / 10 ) * MATERIALS_TEST_SIZE + 27 + i % 10 ) * 4 ] - 127 ) );

		report.expect ( one.drawn_wide == 48 && worst <= 1, stock::writer ( ).add ( "at 0.75 a picture 64 pixels wide is drawn 48 wide, and an even surface keeps its color within " ).number ( worst ).get ( ) );
		one.scaling.scale = 1.0f;
		one.scaling.rate = 1000000.0f;
		materials_draw ( report, on, one, pixels, 8 );
		report.expect ( one.drawn_wide == 32, stock::writer ( ).add ( "a rate no card can hold brings it to the smallest size within 8 frames: " ).number ( one.drawn_wide ).get ( ) );
		one.scaling.rate = 0.0f;
		materials_draw ( report, on, one, pixels, 2 );
		report.expect ( one.drawn_wide == MATERIALS_TEST_SIZE, "without one every pixel is drawn" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::scaling_enlarges_along_edges ( check& report ) {

	materials_case one;
	stock::list < uint8_t > whole;
	stock::list < uint8_t > half;
	stock::list < uint8_t > grown;
	gpu::device on = reference_device_open ( report );
	const int32_t size = 128;
	const float turn = 0.35f;

	if ( gpu::device_valid ( on ) && focusing_begin ( report, one ) ) {

		stock::matrix4 place = stock::translation ( { 0.0f, 0.0f, 0.0f } ) * stock::scaling ( { 1.0f, 1.0f, 0.01f } );
		float* m = one.items [ 0 ].model;

		stock::bytes_copy ( m, &place, 64 );
		m [ 0 ] = stock::cos ( turn );
		m [ 1 ] = stock::sin ( turn );
		m [ 4 ] = -m [ 1 ];
		m [ 5 ] = m [ 0 ];
		one.size = size;

		bool fine = materials_draw ( report, on, one, whole );

		one.scaling.scale = 0.5f;
		one.scaling.sharp = 0.0f;
		fine = fine && materials_draw ( report, on, one, grown );
		one.scaling.scale = 1.0f;
		one.size = size / 2;
		fine = fine && materials_draw ( report, on, one, half );

		if ( fine ) {

			double followed = 0.0;
			double plain = 0.0;
			int32_t least = 255;
			int32_t most = 0;

			for ( int32_t i = 0; i < size * size; i++ ) {

				int32_t x = i % size;
				int32_t y = i / size;
				int32_t left = stock::clamp ( ( x + 1 ) / 2 - 1, 0, size / 2 - 2 );
				int32_t top = stock::clamp ( ( y + 1 ) / 2 - 1, 0, size / 2 - 2 );
				double across = ( x % 2 ) == 0 ? 0.75 : 0.25;
				double down = ( y % 2 ) == 0 ? 0.75 : 0.25;
				const uint8_t* near = half.data ( ) + ( top * ( size / 2 ) + left ) * 4;
				const uint8_t* under = near + ( size / 2 ) * 4;
				double mixed = ( near [ 0 ] * ( 1.0 - across ) + near [ 4 ] * across ) * ( 1.0 - down ) + ( under [ 0 ] * ( 1.0 - across ) + under [ 4 ] * across ) * down;

				if ( x < 2 || y < 2 || x >= size - 2 || y >= size - 2 )
					continue;

				plain += stock::abs ( mixed - whole [ i * 4 ] );
				followed += stock::abs ( static_cast < double > ( grown [ i * 4 ] ) - whole [ i * 4 ] );
				least = stock::min < int32_t > ( least, grown [ i * 4 ] );
				most = stock::max < int32_t > ( most, grown [ i * 4 ] );

			}

			report.expect ( followed < plain * 0.8, stock::writer ( ).add ( "a tilted edge drawn at half the size is nearer the whole picture than one mixed from the nearest four pixels, " ).fixed ( followed / 255.0, 1 ).add ( " against " ).fixed ( plain / 255.0, 1 ).add ( " pixels of light off" ).get ( ) );
			report.expect ( least == 0 && most == 127, stock::writer ( ).add ( "and leaves no brighter or darker rim: " ).number ( least ).add ( " to " ).number ( most ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::scaling_comes_from_the_component ( check& report ) {

	world::world game;
	play::drawing_eye eye;
	lathe::camera_3d lens;
	lathe::resolution_3d resolution;
	const double place [ 3 ] = { 0.0, 1.0, 4.0 };

	world::world_start ( game );

	world::entity camera = world::world_create ( game );

	stock::bytes_copy ( world::world_add ( game, camera, game.types.position ), place, 24 );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lens ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.scaling.scale == 1.0f && eye.scaling.rate == 0.0f, "a camera without resolution_3d draws every pixel" );
	resolution.scale = 0.7f;
	resolution.least = 0.1f;
	resolution.rate = 90.0f;
	resolution.sharp = 3.0f;
	stock::bytes_copy ( world::world_add ( game, camera, game.types.resolution_3d ), &resolution, sizeof ( resolution ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.scaling.scale == 0.7f && eye.scaling.least == 0.25f && eye.scaling.rate == 90.0f && eye.scaling.sharp == 1.0f, "one with it draws what it says, within its limits" );

}

void tests::scaling_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && focusing_begin ( report, one );

	if ( drawn ) {

		one.items.push ( materials_pane ( "red.material", 0.5f, 0.02f ) );
		one.scaling.scale = 0.6f;
		one.scaling.sharp = 0.5f;
		drawn = materials_draw ( report, on, one, pixels [ 0 ] );

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "scaling_matches_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i++ )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 3 ? 1 : 0;

		report.expect ( drawn && off <= pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "an enlarged picture is within 3 of 255 of the processor's in all but " ).number ( off ).add ( " of 16384 values" ).get ( ) );
		one.scaling.scale = 1.0f;
		one.scaling.rate = 1000000.0f;
		materials_draw ( report, session.device, one, pixels [ 1 ], 8 );
		gpu_end ( session );
		report.expect ( one.drawn_wide == 32, stock::writer ( ).add ( "the card's own time brings the size down: " ).number ( one.drawn_wide ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::scaling_tests ( suite& into ) {

	into.add ( "scaling_holds_a_rate", scaling_holds_a_rate );
	into.add ( "scaling_ignores_one_slow_frame", scaling_ignores_one_slow_frame );
	into.add ( "scaling_draws_fewer_pixels", scaling_draws_fewer_pixels );
	into.add ( "scaling_enlarges_along_edges", scaling_enlarges_along_edges );
	into.add ( "scaling_comes_from_the_component", scaling_comes_from_the_component );
	into.add ( "scaling_matches_on_the_graphics_card", scaling_matches_on_the_graphics_card );

}