#include "tests/priming_tests/priming_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/liquids_tests/liquids_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"

bool tests::priming_write ( const priming_case& one ) {

	return materials_write ( one.worn, "one.material", "lathe material 1\ncolor 1 0 0 1\ncode \"one.shade\"\n" ) && materials_write ( one.worn, "one.shade", "surface paint ( surface made, surface_place at ) {\n\tmade.color.rgb = float3 ( 0.0, 0.0, 1.0 );\n\treturn made;\n}\n" );

}

bool tests::priming_begin ( check& report, priming_case& one ) {

	if ( !materials_begin ( report, one.worn ) )
		return false;

	one.worn.items.push ( materials_pane ( "one.material", 2.0f, 0.0f ) );

	return report.expect ( priming_write ( one ), "a red material whose code paints it blue is written" );

}

bool tests::priming_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	priming_case& one = *static_cast < priming_case* > ( given );
	bool fine = true;

	paint.priming = &one.crew;

	if ( one.frame == one.ready ) {

		fine = graphics::priming_start ( one.crew );
		graphics::priming_finish ( paint.meshes );
		graphics::priming_stop ( one.crew );

	}

	if ( one.frame > one.ready && one.later ) {

		fine = fine && materials_write ( one.worn, "one.shade", one.later ) && graphics::canvas_reload ( paint, stock::path_join ( one.worn.root, "one.shade" ) ) == 1;

		if ( one.later_ready ) {

			fine = fine && graphics::priming_start ( one.crew );
			graphics::priming_finish ( paint.meshes );
			graphics::priming_stop ( one.crew );
			one.problem = paint.meshes.paints [ 0 ].problem;

		}

	}

	one.made [ one.frame++ ] = gpu::pipelines_made ( paint.on );

	return materials_fill ( paint, list, &one.worn ) && fine;

}

bool tests::priming_draw ( check& report, gpu::device on, priming_case& one, int32_t frames, stock::list < uint8_t >& pixels ) {

	stock::text why;

	one.frame = 0;
	one.worn.frame = 0;

	bool drawn = graphics::offscreen_draw ( on, MATERIALS_TEST_SIZE, MATERIALS_TEST_SIZE, nullptr, priming_fill, &one, pixels, why, frames );

	return report.expect ( drawn && pixels.count ( ) == MATERIALS_TEST_SIZE * MATERIALS_TEST_SIZE * 4, why.empty ( ) ? "the frames are drawn" : why.get ( ) );

}

void tests::priming_draws_plainly_until_it_is_ready ( check& report ) {

	priming_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && priming_begin ( report, one ) ) {

		if ( priming_draw ( report, on, one, 2, pixels ) )
			report.expect ( materials_near ( pixels, middle, 255, 0, 0, 0 ), "until its code is ready a material shows its own red" );

		one.ready = 1;

		if ( priming_draw ( report, on, one, 2, pixels ) )
			report.expect ( materials_near ( pixels, middle, 0, 0, 255, 0 ), "then the blue its code paints" );

		one.worn.items.push ( liquids_box ( "one.material", 0.5f, 0.0f ) );

		if ( priming_draw ( report, on, one, 3, pixels ) )
			report.same ( one.made [ 2 ], one.made [ 1 ], "and the frame that shows it, on a mesh and as a liquid, makes no pipeline" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.worn.root );

}

void tests::priming_keeps_the_old_look_while_code_changes ( check& report ) {

	priming_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && priming_begin ( report, one ) ) {

		one.ready = 1;
		one.later = "surface paint ( surface made, surface_place at ) {\n\tmade.color.rgb = float3 ( 0.0, 1.0, 0.0 );\n\treturn made;\n}\n";

		if ( priming_draw ( report, on, one, 3, pixels ) )
			report.expect ( materials_near ( pixels, middle, 0, 0, 255, 0 ), "while changed code is read, the material stays blue" );

		one.later_ready = true;

		if ( priming_write ( one ) && priming_draw ( report, on, one, 3, pixels ) )
			report.expect ( materials_near ( pixels, middle, 0, 255, 0, 0 ) && one.problem.empty ( ), "then it turns green" );

		one.later = "surface paint ( surface made, surface_place at ) {\n\treturn lost;\n}\n";

		if ( priming_write ( one ) && priming_draw ( report, on, one, 3, pixels ) )
			report.expect ( materials_near ( pixels, middle, 0, 0, 255, 0 ) && one.problem.starts ( "one.shade, line 2: " ), "code with a mistake leaves it blue and says where the mistake is" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.worn.root );

}

void tests::priming_leaves_nothing_open ( check& report ) {

	priming_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && priming_begin ( report, one ) ) {

		int32_t before = gpu::objects_alive ( on );

		one.ready = 1;
		one.later = "surface paint ( surface made, surface_place at ) {\n\treturn made;\n}\n";

		if ( priming_draw ( report, on, one, 3, pixels ) )
			report.expect ( gpu::objects_alive ( on ) == before && one.crew.jobs.empty ( ), "a canvas that stops with code still to read leaves nothing on the device and no work behind" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.worn.root );

}

void tests::priming_makes_pipelines_on_the_graphics_card ( check& report ) {

	priming_case one;
	gpu_session session;
	stock::list < uint8_t > pixels;

	if ( !priming_begin ( report, one ) )
		return;

	if ( gpu_begin ( "priming_makes_pipelines_on_the_graphics_card", report, session ) ) {

		one.ready = 1;
		one.worn.items.push ( liquids_box ( "one.material", 0.5f, 0.0f ) );

		if ( priming_draw ( report, session.device, one, 3, pixels ) )
			report.same ( one.made [ 2 ], one.made [ 1 ], "the pipelines another thread made are all the next frame needs" );

		one.worn.items.remove ( 1 );

		if ( priming_draw ( report, session.device, one, 2, pixels ) )
			report.expect ( materials_near ( pixels, MATERIALS_TEST_SIZE / 2, 0, 0, 255, 1 ), "and they paint the material blue" );

		gpu_end ( session );

	}

	os::folder_remove_tree ( one.worn.root );

}

void tests::priming_tests ( suite& into ) {

	into.add ( "priming_draws_plainly_until_it_is_ready", priming_draws_plainly_until_it_is_ready );
	into.add ( "priming_keeps_the_old_look_while_code_changes", priming_keeps_the_old_look_while_code_changes );
	into.add ( "priming_leaves_nothing_open", priming_leaves_nothing_open );
	into.add ( "priming_makes_pipelines_on_the_graphics_card", priming_makes_pipelines_on_the_graphics_card );

}