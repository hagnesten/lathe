#include "tests/profiler_gpu_tests/profiler_gpu_tests.h"
#include "tests/profiler_tests/profiler_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/graph_tests/graph_tests.h"
#include "tools/profiler/marks/marks.h"
#include "graphics/offscreen/offscreen.h"
#include "graphics/pictures/pictures.h"
#include "gpu/timing/timing.h"
#include "gpu/frames/frames.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::profiler_has_pass ( const tools::profile_capture& capture, const tools::profile_frame& frame, const char* name ) {

	for ( const tools::profile_pass& pass : frame.passes )
		if ( stock::equal ( tools::capture_name_text ( capture, pass.name ), name ) )
			return true;

	return false;

}

bool tests::profiler_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	( void ) list;
	( void ) given;

	const float red [ 4 ] = { 1.0f, 0.0f, 0.0f, 1.0f };

	graphics::canvas_rectangle ( paint, 4.0f, 4.0f, 24.0f, 24.0f, red );

	return true;

}

void tests::profiler_marks_asset_loads ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-profile-loads", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	image::picture square;
	stock::list < uint8_t > png;
	stock::list < uint8_t > rgba;
	stock::text path = stock::path_join ( root, stock::text ( "crate.png" ) );
	tools::profile_capture capture;
	int32_t width = 0;
	int32_t height = 0;

	square.create ( 4, 4, image::layout::RGBA8 );
	image::png_write ( square, png );
	os::file_replace ( path, png.data ( ), png.count ( ) );
	tools::capture_start ( capture, 4 );

	bool loaded = graphics::pictures_load ( path, 64, width, height, rgba );
	tools::profile_counts counts;

	tools::capture_frame ( capture, counts );

	const tools::profile_frame* frame = tools::capture_at ( capture, 0 );
	const tools::profile_mark* load = frame ? profiler_find ( capture, *frame, path.get ( ), 0 ) : nullptr;

	report.expect ( loaded && load && load->group == static_cast < uint8_t > ( tools::mark_group::LOAD ) && load->length > 0, "loading a picture is marked as a load named by its file, for the loading lane" );

	tools::capture_stop ( capture );
	os::folder_remove_tree ( root );

}

void tests::profiler_times_passes_on_the_reference_renderer ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	tools::profile_capture capture;
	stock::list < uint8_t > pixels;
	stock::text why;
	gpu::timing_frame timed;

	report.expect ( gpu::timing_want ( on, true, why ), why.get ( ) );
	tools::capture_start ( capture, 8 );
	report.expect ( graphics::offscreen_draw ( on, 64, 64, nullptr, profiler_fill, nullptr, pixels, why ), why.get ( ) );

	uint64_t ended = 0;
	int64_t draws = 0;
	int64_t triangles = 0;

	report.expect ( gpu::frame_counts ( on, ended, draws, triangles ) && ended == gpu::frame_number ( on ) && draws >= 1 && triangles >= 2, "the device counts a frame's draws and triangles" );
	report.expect ( gpu::timing_flush ( on, timed ) && timed.frame == ended && timed.passes.count ( ) == 1 && stock::equal ( timed.passes [ 0 ].name, "offscreen" ) && timed.passes [ 0 ].start == 0 && timed.passes [ 0 ].length > 0, "the reference renderer times each pass with its own clock" );

	tools::profile_counts counts;
	stock::list < tools::gpu_pass_in > passes;

	counts.draws = draws;
	counts.triangles = triangles;
	counts.gpu_frame = ended;
	tools::capture_frame ( capture, counts );

	for ( const gpu::timing_pass& one : timed.passes ) {

		tools::gpu_pass_in made;

		made.name = one.name;
		made.start = one.start;
		made.length = one.length;
		made.depth = one.depth;
		passes.push ( made );

	}

	const tools::profile_frame* frame = tools::capture_at ( capture, 0 );

	report.expect ( tools::capture_gpu ( capture, ended, passes.data ( ), passes.count ( ) ) && frame && frame->gpu_done && profiler_has_pass ( capture, *frame, "offscreen" ) && frame->gpu_length > 0, "the passes land in the graphics card lane of the frame that drew them" );
	report.expect ( frame && profiler_count ( capture, *frame, "canvas upload" ) == 1 && profiler_count ( capture, *frame, "canvas draw" ) == 1 && profiler_find ( capture, *frame, "canvas draw", 0 )->group == static_cast < uint8_t > ( tools::mark_group::PASS ), "and the processor side of each pass is marked on its thread" );

	graphics::graph_pool pool;
	graphics::graph graph;
	stock::writer log;
	gpu::texture output = graph_output_make ( on, 16 );
	gpu::clear_value black;
	graphics::graph_texture_desc half;
	uint64_t ticket = 0;

	half.scale = 0.5f;
	half.name = "shadow";
	graphics::graph_begin ( graph, on, pool, 16, 16 );

	graphics::graph_texture screen = graphics::graph_import ( graph, output, "screen" );
	graphics::graph_texture shadow = graphics::graph_create ( graph, half );
	int32_t shadows = graphics::graph_add ( graph, "shadows", graph_log_work, &log );
	int32_t scene = graphics::graph_add ( graph, "scene", graph_log_work, &log );

	graphics::graph_clears ( graph, shadows, shadow, graphics::graph_use::COLOR, black );
	graphics::graph_reads ( graph, scene, shadow, graphics::graph_use::SAMPLED );
	graphics::graph_clears ( graph, scene, screen, graphics::graph_use::COLOR, black );
	report.expect ( graph_run_frame ( graph, on, ticket ), "a frame graph records" );
	report.expect ( gpu::timing_flush ( on, timed ) && timed.passes.count ( ) == 2 && stock::equal ( timed.passes [ 0 ].name, "shadows" ) && stock::equal ( timed.passes [ 1 ].name, "scene" ) && timed.passes [ 1 ].start >= timed.passes [ 0 ].start + timed.passes [ 0 ].length, "every frame graph pass is timed on the graphics card under its name, in order" );

	tools::capture_frame ( capture, counts );
	frame = tools::capture_at ( capture, 1 );
	report.expect ( frame && profiler_count ( capture, *frame, "shadows" ) == 1 && profiler_count ( capture, *frame, "scene" ) == 1 && profiler_find ( capture, *frame, "scene", 0 )->group == static_cast < uint8_t > ( tools::mark_group::PASS ), "and marked on the processor while it records" );

	graphics::graph_pool_drop ( pool, on );
	gpu::texture_destroy ( on, output );
	gpu::timing_want ( on, false, why );
	gpu::device_close ( on );
	tools::capture_stop ( capture );

}

void tests::profiler_times_passes_on_vulkan ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "profiler_times_passes_on_vulkan", report, session ) )
		return;

	stock::text why;
	stock::list < uint8_t > pixels;
	gpu::timing_frame timed;

	if ( !gpu::timing_want ( session.device, true, why ) ) {

		report.expect ( !why.empty ( ), "a device that cannot time passes says why" );
		skip_now ( why.get ( ) );
		gpu_end ( session );

		return;

	}

	report.expect ( graphics::offscreen_draw ( session.device, 64, 64, nullptr, profiler_fill, nullptr, pixels, why ), why.get ( ) );
	report.expect ( gpu::timing_flush ( session.device, timed ) && timed.passes.count ( ) == 1 && stock::equal ( timed.passes [ 0 ].name, "offscreen" ) && timed.passes [ 0 ].start == 0 && timed.passes [ 0 ].length > 0 && timed.passes [ 0 ].length < 1000000000, "Vulkan timestamps time the pass on the graphics card" );

	gpu::timing_want ( session.device, false, why );
	gpu_end ( session );

}

void tests::profiler_gpu_tests ( suite& into ) {

	into.add ( "profiler_marks_asset_loads", profiler_marks_asset_loads );
	into.add ( "profiler_times_passes_on_the_reference_renderer", profiler_times_passes_on_the_reference_renderer );
	into.add ( "profiler_times_passes_on_vulkan", profiler_times_passes_on_vulkan );

}