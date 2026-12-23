#include "tests/scaling_tests/scaling_tests.h"
#include "tests/focusing_tests/focusing_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "graphics/offscreen/offscreen.h"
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

void tests::scaling_tilt ( graphics::mesh_item& pane, float turn ) {

	pane.model [ 0 ] = stock::cos ( turn );
	pane.model [ 1 ] = stock::sin ( turn );
	pane.model [ 4 ] = -pane.model [ 1 ];
	pane.model [ 5 ] = pane.model [ 0 ];

}

void tests::scaling_enlarges_along_edges ( check& report ) {

	materials_case one;
	stock::list < uint8_t > whole;
	stock::list < uint8_t > half;
	stock::list < uint8_t > grown;
	gpu::device on = reference_device_open ( report );
	const int32_t size = 128;

	if ( gpu::device_valid ( on ) && focusing_begin ( report, one ) ) {

		scaling_tilt ( one.items [ 0 ], 0.35f );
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

double tests::scaling_apart ( const stock::list < uint8_t >& a, const stock::list < uint8_t >& b ) {

	double sum = 0.0;

	for ( int32_t i = 0; i < a.count ( ) && i < b.count ( ); i += 4 )
		sum += static_cast < double > ( stock::abs ( a [ i ] - b [ i ] ) ) / 127.0;

	return sum;

}

void tests::scaling_fills_in_over_frames ( check& report ) {

	materials_case one;
	stock::list < uint8_t > whole;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t frames = 12;
	const float step = 0.043f;

	if ( gpu::device_valid ( on ) && focusing_begin ( report, one ) ) {

		double off [ 4 ] = { };

		scaling_tilt ( one.items [ 0 ], 0.35f );
		one.time_step = 1.0 / 60.0;
		one.anti_aliasing = POST_SAMPLES_8;

		bool fine = materials_draw ( report, on, one, whole );

		one.scaling.scale = 0.5f;
		one.scaling.sharp = 0.0f;
		fine = fine && materials_draw ( report, on, one, pixels );
		off [ 0 ] = scaling_apart ( pixels, whole );
		one.anti_aliasing = POST_TEMPORAL;
		fine = fine && materials_draw ( report, on, one, pixels, OFFSCREEN_SETTLED );
		off [ 1 ] = scaling_apart ( pixels, whole );
		one.items [ 0 ].model [ 12 ] = -step * static_cast < float > ( frames - 1 );
		one.slide = step;
		one.moved_over = 1.0 / 60.0;
		fine = fine && materials_draw ( report, on, one, pixels, frames );
		off [ 2 ] = scaling_apart ( pixels, whole );
		one.slide = 0.0f;
		one.moved_over = 0.0;
		one.items [ 0 ].model [ 12 ] = 0.0f;
		fine = fine && materials_draw ( report, on, one, pixels );
		off [ 3 ] = scaling_apart ( pixels, whole );
		report.expect ( fine && off [ 1 ] < off [ 0 ] * 0.4, stock::writer ( ).add ( "a tilted pane drawn at half the size is " ).fixed ( off [ 1 ], 1 ).add ( " pixels off the whole picture once its frames are gathered, " ).fixed ( off [ 0 ], 1 ).add ( " when each is enlarged alone" ).get ( ) );
		report.expect ( off [ 2 ] < off [ 3 ] * 0.7, stock::writer ( ).add ( "and " ).fixed ( off [ 2 ], 1 ).add ( " while it slides 1.4 pixels a frame, where one frame alone is " ).fixed ( off [ 3 ], 1 ).add ( " off" ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::scaling_forgets_what_changed ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && materials_begin ( report, one ) && report.expect ( materials_write ( one, "one.material", "lathe material 1\ncolor 0.5 0.5 0.5 1\n" ), "a gray material is written" ) ) {

		one.items.push ( materials_pane ( "one.material", 1.0f, 0.0f ) );
		one.anti_aliasing = POST_TEMPORAL;
		one.scaling.scale = 0.5f;
		one.later = "lathe material 1\ncolor 0.1 0.1 0.1 1\n";
		one.later_from = 24;

		if ( materials_draw ( report, on, one, pixels, one.later_from + 1 ) )
			report.expect ( stock::abs ( pixels [ ( 32 * MATERIALS_TEST_SIZE + 32 ) * 4 ] - 26 ) <= 2, "a still pane that turns dark is dark in the next frame, whatever was gathered before" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::scaling_keeps_fine_stripes ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const uint8_t dark [ 4 ] = { 0, 0, 0, 255 };
	const uint8_t light [ 4 ] = { 255, 255, 255, 255 };

	if ( gpu::device_valid ( on ) && materials_begin ( report, one ) && report.expect ( materials_picture ( one, "stripes.tga", "aabb", dark, light ) && materials_write ( one, "stripes.material", "lathe material 1\npicture \"stripes.tga\"\ntiling 8 1\n" ), "stripes two pixels wide are written" ) ) {

		const int32_t ways [ 3 ] = { POST_SAMPLES_4, POST_SAMPLES_4, POST_TEMPORAL };
		int32_t apart [ 3 ] = { };

		one.items.push ( materials_pane ( "stripes.material", 1.0f, 0.0f ) );

		for ( int32_t way = 0; way < 3; way++ ) {

			apart [ way ] = 255;
			one.anti_aliasing = ways [ way ];
			one.scaling.scale = way > 0 ? 0.5f : 1.0f;

			for ( int32_t moved = 0; moved < 2; moved++ ) {

				int32_t least = 255;
				int32_t most = 0;

				one.items [ 0 ].model [ 12 ] = static_cast < float > ( moved ) / 32.0f;

				if ( !materials_draw ( report, on, one, pixels, way == 2 ? 48 : 1 ) )
					break;

				for ( int32_t x = 24; x < 40; x++ ) {

					least = stock::min < int32_t > ( least, pixels [ ( 32 * MATERIALS_TEST_SIZE + x ) * 4 ] );
					most = stock::max < int32_t > ( most, pixels [ ( 32 * MATERIALS_TEST_SIZE + x ) * 4 ] );

				}

				apart [ way ] = stock::min ( apart [ way ], most - least );

			}

		}

		report.expect ( apart [ 2 ] > apart [ 0 ] / 2 && apart [ 2 ] > apart [ 1 ], stock::writer ( ).add ( "stripes as fine as half the size can hold, or a pixel aside from that, stand " ).number ( apart [ 2 ] ).add ( " of 255 apart once gathered, " ).number ( apart [ 1 ] ).add ( " enlarged from one frame and " ).number ( apart [ 0 ] ).add ( " at the whole size" ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::scaling_blurs_a_gathered_picture ( check& report ) {

	materials_case one;
	stock::list < uint8_t > whole;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && focusing_begin ( report, one ) ) {

		one.items [ 0 ].material = stock::name ( "red.material" );
		focusing_place ( one.items [ 0 ], 0.0f, -3.0f, 1.0f, 1.0f );
		one.focus.scale = 0.28125f;
		one.anti_aliasing = POST_TEMPORAL;

		bool fine = materials_draw ( report, on, one, whole, 24 );

		one.scaling.scale = 0.5f;
		fine = fine && materials_draw ( report, on, one, pixels, 48 );

		double off = scaling_apart ( pixels, whole );
		double lit = 0.0;
		int32_t worst = 0;

		for ( int32_t i = 0; fine && i < whole.count ( ); i += 4 ) {

			worst = stock::max ( worst, stock::abs ( whole [ i ] - pixels [ i ] ) );
			lit += static_cast < double > ( whole [ i ] ) / 127.0;

		}

		report.expect ( fine && lit > 50.0 && off < lit * 0.05 && worst < 40, stock::writer ( ).add ( "a pane out of focus is blurred as wide at half the size: " ).fixed ( off, 1 ).add ( " of " ).fixed ( lit, 1 ).add ( " pixels of light apart, " ).number ( worst ).add ( " of 255 at most" ).get ( ) );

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
	stock::list < uint8_t > pixels [ 2 ] [ 2 ];
	const int32_t ways [ 2 ] = { one.anti_aliasing, POST_TEMPORAL };
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && focusing_begin ( report, one );

	if ( drawn ) {

		one.items.push ( materials_pane ( "red.material", 0.5f, 0.02f ) );
		one.scaling.scale = 0.6f;
		one.scaling.sharp = 0.5f;

		for ( int32_t way = 0; drawn && way < 2; way++ ) {

			one.anti_aliasing = ways [ way ];
			drawn = materials_draw ( report, on, one, pixels [ way ] [ 0 ], OFFSCREEN_SETTLED );

		}

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "scaling_matches_on_the_graphics_card", report, session ) ) {

		for ( int32_t way = 0; drawn && way < 2; way++ ) {

			int32_t off = 0;

			one.anti_aliasing = ways [ way ];
			drawn = materials_draw ( report, session.device, one, pixels [ way ] [ 1 ], OFFSCREEN_SETTLED );

			for ( int32_t i = 0; drawn && i < pixels [ way ] [ 0 ].count ( ); i++ )
				off += stock::abs ( pixels [ way ] [ 0 ] [ i ] - pixels [ way ] [ 1 ] [ i ] ) > 3 ? 1 : 0;

			report.expect ( drawn && off <= pixels [ way ] [ 0 ].count ( ) / 200, stock::writer ( ).add ( way > 0 ? "a gathered" : "an enlarged" ).add ( " picture is within 3 of 255 of the processor's in all but " ).number ( off ).add ( " of 16384 values" ).get ( ) );

		}

		one.anti_aliasing = ways [ 0 ];
		one.scaling.scale = 1.0f;
		one.scaling.rate = 1000000.0f;
		materials_draw ( report, session.device, one, pixels [ 0 ] [ 1 ], 8 );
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
	into.add ( "scaling_fills_in_over_frames", scaling_fills_in_over_frames );
	into.add ( "scaling_forgets_what_changed", scaling_forgets_what_changed );
	into.add ( "scaling_keeps_fine_stripes", scaling_keeps_fine_stripes );
	into.add ( "scaling_blurs_a_gathered_picture", scaling_blurs_a_gathered_picture );
	into.add ( "scaling_comes_from_the_component", scaling_comes_from_the_component );
	into.add ( "scaling_matches_on_the_graphics_card", scaling_matches_on_the_graphics_card );

}