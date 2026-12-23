#include "tests/profiler_overlay_tests/profiler_overlay_tests.h"
#include "tests/profiler_view_tests/profiler_view_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/profiling/profiling.h"
#include "workshop/overlaying/overlaying.h"
#include "program/editing/editing.h"
#include "graphics/offscreen/offscreen.h"

void tests::profiler_overlays_read_the_profiler ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	stock::list < stock::text > lines;

	profiler_shell_start ( made, registry, at, font, bytes );

	tools::profile_capture& capture = made.profiling.capture;
	int32_t tick = 0;
	int32_t move = 0;
	int32_t turn = 0;

	tools::capture_reset ( capture, 60 );
	tick = tools::capture_name ( capture, "tick" );
	move = tools::capture_name ( capture, "lathe_move" );
	turn = tools::capture_name ( capture, "lathe_turn" );

	for ( int32_t i = 0; i < 30; i++ ) {

		tools::profile_frame& frame = tools::capture_push ( capture );
		tools::profile_mark marks [ 3 ];

		frame.number = static_cast < uint64_t > ( i + 1 );
		frame.length = 16666667;
		frame.counts.draws = 120;
		frame.counts.triangles = 24000;
		frame.counts.entities = 50;
		frame.counts.ticks = 1;
		marks [ 0 ].name = tick;
		marks [ 0 ].group = static_cast < uint8_t > ( tools::mark_group::TICK );
		marks [ 0 ].length = 2000000;
		marks [ 1 ].name = move;
		marks [ 1 ].group = static_cast < uint8_t > ( tools::mark_group::SYSTEM );
		marks [ 1 ].depth = 2;
		marks [ 1 ].length = 1200000;
		marks [ 2 ].name = turn;
		marks [ 2 ].group = static_cast < uint8_t > ( tools::mark_group::SYSTEM );
		marks [ 2 ].depth = 2;
		marks [ 2 ].length = 500000;

		for ( int32_t m = 0; m < 3; m++ )
			frame.marks.push ( marks [ m ] );

	}

	workshop::overlaying_lines ( made, 1.0f, lines );
	report.expect ( lines.count ( ) == 7 && lines [ 0 ] == "60 fps  (stopped)" && lines [ 1 ] == "16.7 ms a frame, slowest 16.7 ms" && lines [ 2 ] == "tick 2.00 ms, 1 a frame" && lines [ 3 ] == "120 draws, 24.0 k triangles", lines.count ( ) > 3 ? lines [ 3 ].get ( ) : "too few lines" );
	report.expect ( lines.count ( ) == 7 && lines [ 4 ].starts ( "50 entities" ) && lines [ 5 ] == "lathe_move  1.20 ms" && lines [ 6 ] == "lathe_turn  500 us", "the overlay lists the entities, memory and the costliest systems from the profiler" );

	workshop::overlaying_lines ( made, 0.75f, lines );
	report.expect ( lines.count ( ) == 7 && lines [ 3 ] == "120 draws, 24.0 k triangles, 3D at 75%", "a scene drawn smaller than it is shown says how much" );

	report.expect ( workshop::actions_command ( registry, at, "scene_stats shown=on" ).fine && made.profiling.overlay_scene && workshop::actions_command ( registry, at, "game_stats shown=on" ).fine && made.stats_shown, "scene_stats and game_stats turn the overlays on" );

	workshop::shell_profile_frame ( made, 0, 0, 0 );
	report.expect ( capture.recording && tools::capture_count ( capture ) == 0, "an overlay that is on starts the profiler recording" );

	workshop::shell_profile_frame ( made, 4, 8, 0 );
	report.expect ( tools::capture_count ( capture ) == 1 && tools::capture_at ( capture, 0 )->counts.draws == 4, "each editor frame then lands in it with its draw counts" );

	workshop::shell_act ( made, "profiler_pause" );
	workshop::shell_profile_frame ( made, 0, 0, 0 );
	workshop::overlaying_lines ( made, 1.0f, lines );
	report.expect ( !capture.recording && !lines.empty ( ) && lines [ 0 ].find ( "(paused)" ) >= 0, "a paused profiler stays paused and the overlay says so" );

	workshop::shell_act ( made, "workspace_use name=2D" );
	workshop::shell_show ( made, workshop::dock_view::SCENE );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::SELECTABLE, "Stats" );
	report.expect ( !made.profiling.overlay_scene && made.log.back ( ).starts ( "scene_stats shown=off" ), "the Scene view's Stats button turns its overlay off through scene_stats" );

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		program::editing_picture picture;
		stock::list < uint8_t > pixels;
		stock::text why;

		made.profiling.overlay_scene = true;
		picture.made = &made;
		report.expect ( graphics::offscreen_draw ( on, 640, 400, nullptr, program::editing_fill, &picture, pixels, why ), why.empty ( ) ? "the overlay paints over the Scene view" : why.get ( ) );
		gpu::device_close ( on );

	}

}

void tests::profiler_overlay_tests ( suite& into ) {

	into.add ( "profiler_overlays_read_the_profiler", profiler_overlays_read_the_profiler );

}