#include "tests/graph_tests/graph_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_resources_tests/gpu_resources_tests.h"
#include "gpu/frames/frames.h"

void tests::graph_log_work ( graphics::graph_context& context, void* data ) {

	stock::writer& log = *static_cast < stock::writer* > ( data );

	log.add ( context.frame->passes [ context.pass ].name ).letter ( ' ' );

}

void tests::graph_triangle_work ( graphics::graph_context& context, void* data ) {

	graph_triangle_job& job = *static_cast < graph_triangle_job* > ( data );

	gpu::pipeline_set ( context.list, job.kit->drawn );
	gpu::draw_data ( context.list, &job.corners, TRIANGLE_DRAW_DATA );
	gpu::draw ( context.list, 3 );

}

void tests::graph_copy_work ( graphics::graph_context& context, void* data ) {

	graph_copy_job& job = *static_cast < graph_copy_job* > ( data );
	gpu::texture_copy region;

	region.width = job.size;
	region.height = job.size;
	gpu::copy_to_buffer ( context.list, graphics::graph_real ( context, job.source ), job.to, region );

}

gpu::texture tests::graph_output_make ( gpu::device on, int32_t size ) {

	gpu::texture_desc desc;

	desc.width = size;
	desc.height = size;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_SOURCE;

	return gpu::texture_make ( on, desc );

}

bool tests::graph_run_frame ( graphics::graph& frame, gpu::device on, uint64_t& ticket ) {

	if ( !graphics::graph_compile ( frame ) )
		return false;

	gpu::frame_begin ( on );

	gpu::commands list = gpu::commands_begin ( on );
	bool fine = graphics::graph_record ( frame, list );

	ticket = gpu::commands_submit ( on, list );
	gpu::frame_end ( on );
	graphics::graph_end ( frame );

	return fine;

}

void tests::graph_culls_passes_nothing_uses ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	graphics::graph_pool pool;
	graphics::graph frame;
	stock::writer log;
	gpu::texture output = graph_output_make ( on, 32 );
	gpu::clear_value black;
	graphics::graph_texture_desc half;

	half.scale = 0.5f;
	half.name = "shadow";
	graphics::graph_begin ( frame, on, pool, 32, 32 );

	graphics::graph_texture screen = graphics::graph_import ( frame, output, "screen" );
	graphics::graph_texture shadow = graphics::graph_create ( frame, half );

	half.name = "unused";

	graphics::graph_texture unused = graphics::graph_create ( frame, half );
	int32_t first = graphics::graph_add ( frame, "first", graph_log_work, &log );
	int32_t shadows = graphics::graph_add ( frame, "shadows", graph_log_work, &log );
	int32_t scene = graphics::graph_add ( frame, "scene", graph_log_work, &log );
	int32_t sound = graphics::graph_add ( frame, "sound", graph_log_work, &log );

	graphics::graph_clears ( frame, first, unused, graphics::graph_use::COLOR, black );
	graphics::graph_clears ( frame, shadows, shadow, graphics::graph_use::COLOR, black );
	graphics::graph_reads ( frame, scene, shadow, graphics::graph_use::SAMPLED );
	graphics::graph_clears ( frame, scene, screen, graphics::graph_use::COLOR, black );
	graphics::graph_keep ( frame, sound );

	uint64_t ticket = 0;

	report.expect ( graph_run_frame ( frame, on, ticket ), "the graph compiles and records" );
	report.same ( stock::text ( log.get ( ) ), "shadows scene sound ", "the pass whose texture nothing reads is dropped; the others run in declaration order" );
	report.expect ( !frame.passes [ first ].kept && frame.passes [ sound ].kept, "a pass marked keep runs although it writes nothing" );
	report.expect ( frame.resources [ 1 ].real.width == 16 && frame.resources [ 1 ].real.height == 16, "a texture at half scale is half the output's size" );
	report.expect ( frame.resources [ 2 ].first_use < 0 && frame.resources [ 2 ].texture.value == 0, "the culled pass's texture never gets memory" );
	graphics::graph_pool_drop ( pool, on );
	gpu::texture_destroy ( on, output );
	gpu::device_close ( on );

}

void tests::graph_reuses_memory_between_lifetimes ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	graphics::graph_pool pool;
	gpu::texture output = graph_output_make ( on, 16 );
	gpu::clear_value black;
	uint32_t textures [ 2 ] [ 3 ] = { };

	for ( int32_t round = 0; round < 2; round++ ) {

		graphics::graph frame;
		graphics::graph_texture_desc desc;

		graphics::graph_begin ( frame, on, pool, 16, 16 );

		graphics::graph_texture screen = graphics::graph_import ( frame, output, "screen" );

		desc.name = "a";

		graphics::graph_texture a = graphics::graph_create ( frame, desc );

		desc.name = "b";

		graphics::graph_texture b = graphics::graph_create ( frame, desc );

		desc.name = "c";

		graphics::graph_texture c = graphics::graph_create ( frame, desc );
		int32_t passes [ 5 ] = { };
		const char* names [ 5 ] = { "make a", "make c", "use a", "make b", "use b and c" };

		for ( int32_t p = 0; p < 5; p++ )
			passes [ p ] = graphics::graph_add ( frame, names [ p ], nullptr, nullptr );

		graphics::graph_clears ( frame, passes [ 0 ], a, graphics::graph_use::COLOR, black );
		graphics::graph_clears ( frame, passes [ 1 ], c, graphics::graph_use::COLOR, black );
		graphics::graph_reads ( frame, passes [ 2 ], a, graphics::graph_use::SAMPLED );
		graphics::graph_writes ( frame, passes [ 2 ], screen, graphics::graph_use::COLOR );
		graphics::graph_clears ( frame, passes [ 3 ], b, graphics::graph_use::COLOR, black );
		graphics::graph_reads ( frame, passes [ 4 ], b, graphics::graph_use::SAMPLED );
		graphics::graph_reads ( frame, passes [ 4 ], c, graphics::graph_use::SAMPLED );
		graphics::graph_writes ( frame, passes [ 4 ], screen, graphics::graph_use::COLOR );

		uint64_t ticket = 0;

		report.expect ( graph_run_frame ( frame, on, ticket ), "a frame with three transient textures runs" );

		for ( int32_t t = 0; t < 3; t++ )
			textures [ round ] [ t ] = frame.resources [ t + 1 ].texture.value;

	}

	report.expect ( textures [ 0 ] [ 0 ] == textures [ 0 ] [ 1 ], "b takes a's memory once a's last reader has run" );
	report.expect ( textures [ 0 ] [ 2 ] != textures [ 0 ] [ 0 ], "c, alive at the same time as a, gets its own" );
	report.same ( pool.made, 2, "three textures need only two allocations" );
	report.expect ( textures [ 1 ] [ 0 ] == textures [ 0 ] [ 0 ] && textures [ 1 ] [ 2 ] == textures [ 0 ] [ 2 ], "the next frame reuses the pool instead of making textures" );
	graphics::graph_pool_trim ( pool, on, 0 );
	report.same ( pool.entries.count ( ), 2, "trimming keeps textures used this frame" );
	pool.frame += 10;
	graphics::graph_pool_trim ( pool, on, 5 );
	report.same ( pool.entries.count ( ), 0, "and drops the ones idle for longer than asked" );
	gpu::texture_destroy ( on, output );
	gpu::device_close ( on );

}

void tests::graph_picks_load_and_store_choices ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	graphics::graph_pool pool;
	graphics::graph frame;
	gpu::texture output = graph_output_make ( on, 16 );
	gpu::clear_value black;
	graphics::graph_texture_desc desc;
	graphics::graph_texture_desc depth_desc;

	desc.name = "color";
	depth_desc.name = "depth";
	depth_desc.pixels = gpu::format::D32_FLOAT;
	graphics::graph_begin ( frame, on, pool, 16, 16 );

	graphics::graph_texture screen = graphics::graph_import ( frame, output, "screen" );
	graphics::graph_texture color = graphics::graph_create ( frame, desc );
	graphics::graph_texture depth = graphics::graph_create ( frame, depth_desc );
	int32_t draw = graphics::graph_add ( frame, "draw", nullptr, nullptr );
	int32_t more = graphics::graph_add ( frame, "more", nullptr, nullptr );
	int32_t show = graphics::graph_add ( frame, "show", nullptr, nullptr );

	graphics::graph_writes ( frame, draw, color, graphics::graph_use::COLOR );
	graphics::graph_clears ( frame, draw, depth, graphics::graph_use::DEPTH, black );
	graphics::graph_writes ( frame, more, color, graphics::graph_use::COLOR );
	graphics::graph_writes ( frame, more, depth, graphics::graph_use::DEPTH );
	graphics::graph_reads ( frame, show, color, graphics::graph_use::SAMPLED );
	graphics::graph_writes ( frame, show, screen, graphics::graph_use::COLOR );

	uint64_t ticket = 0;

	report.expect ( graph_run_frame ( frame, on, ticket ), "the frame runs" );

	const graphics::graph_access* accesses [ 3 ] = { frame.passes [ draw ].accesses, frame.passes [ more ].accesses, frame.passes [ show ].accesses };

	report.expect ( accesses [ 0 ] [ 0 ].load == gpu::load_choice::DISCARD, "a first write that asks to load a new texture loads nothing" );
	report.expect ( accesses [ 0 ] [ 0 ].store == gpu::store_choice::STORE && accesses [ 0 ] [ 1 ].store == gpu::store_choice::STORE, "targets a later pass uses are stored" );
	report.expect ( accesses [ 1 ] [ 1 ].store == gpu::store_choice::DISCARD, "depth nothing reads afterwards is discarded" );
	report.expect ( accesses [ 2 ] [ 1 ].store == gpu::store_choice::STORE, "the imported screen is always stored" );

	stock::writer text;

	graphics::graph_write_text ( frame, text );
	report.expect ( stock::text ( text.get ( ) ).find ( "writes depth as depth, load then discard" ) >= 0 && stock::text ( text.get ( ) ).find ( "texture screen 16x16" ) >= 0, "the graph prints its passes, choices and textures" );
	graphics::graph_pool_drop ( pool, on );
	gpu::texture_destroy ( on, output );
	gpu::device_close ( on );

}

void tests::graph_refuses_bad_orders ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	graphics::graph_pool pool;
	graphics::graph frame;
	graphics::graph_texture_desc desc;
	gpu::clear_value black;

	desc.name = "late";
	graphics::graph_begin ( frame, on, pool, 8, 8 );

	graphics::graph_texture late = graphics::graph_create ( frame, desc );
	int32_t early = graphics::graph_add ( frame, "early", nullptr, nullptr );
	int32_t maker = graphics::graph_add ( frame, "maker", nullptr, nullptr );

	graphics::graph_reads ( frame, early, late, graphics::graph_use::SAMPLED );
	graphics::graph_clears ( frame, maker, late, graphics::graph_use::COLOR, black );
	graphics::graph_keep ( frame, early );
	report.expect ( !graphics::graph_compile ( frame ), "a read of a texture before anything writes it is refused" );
	report.expect ( frame.problem.find ( "before any pass writes it" ) >= 0 && frame.problem.find ( "early" ) >= 0 && frame.problem.find ( "late" ) >= 0, "and the message names the pass and the texture" );

	graphics::graph other;
	graphics::graph_texture missing;

	missing.value = 9;
	graphics::graph_begin ( other, on, pool, 8, 8 );

	int32_t pass = graphics::graph_add ( other, "pass", nullptr, nullptr );

	report.expect ( !graphics::graph_reads ( other, pass, missing, graphics::graph_use::SAMPLED ), "a texture that does not exist is refused" );

	graphics::graph third;

	graphics::graph_begin ( third, on, pool, 8, 8 );

	graphics::graph_texture real = graphics::graph_create ( third, desc );
	int32_t mixed = graphics::graph_add ( third, "mixed", nullptr, nullptr );

	report.expect ( !graphics::graph_reads ( third, mixed, real, graphics::graph_use::COLOR ), "a read that names a writing use is refused" );
	report.expect ( !graphics::graph_record ( third, gpu::commands ( ) ), "recording before compiling is refused" );
	graphics::graph_pool_drop ( pool, on );
	gpu::device_close ( on );

}

void tests::graph_draws_through_a_transient_texture ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	gpu_triangle_kit kit;

	report.expect ( gpu_triangle_kit_make ( on, kit, 32 ), "the triangle pipeline is made" );

	graphics::graph_pool pool;
	graphics::graph frame;
	graphics::graph_texture_desc desc;
	graph_triangle_job triangle;
	graph_copy_job copy;
	gpu::clear_value black;
	const float spots [ 3 ] [ 2 ] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { -1.0f, 1.0f } };

	black.real [ 3 ] = 1.0f;
	triangle.kit = &kit;

	for ( int32_t i = 0; i < 3; i++ ) {

		triangle.corners.positions [ i ] [ 0 ] = spots [ i ] [ 0 ];
		triangle.corners.positions [ i ] [ 1 ] = spots [ i ] [ 1 ];
		triangle.corners.positions [ i ] [ 3 ] = 1.0f;
		triangle.corners.colors [ i ] [ 0 ] = 1.0f;
		triangle.corners.colors [ i ] [ 3 ] = 1.0f;

	}

	desc.name = "picture";
	copy.to = gpu_readback_buffer ( on, 32 * 32 * 4 );
	copy.size = 32;
	graphics::graph_begin ( frame, on, pool, 32, 32 );

	graphics::graph_texture picture = graphics::graph_create ( frame, desc );
	int32_t draw = graphics::graph_add ( frame, "draw", graph_triangle_work, &triangle );
	int32_t read = graphics::graph_add ( frame, "read back", graph_copy_work, &copy );

	copy.source = picture;
	graphics::graph_clears ( frame, draw, picture, graphics::graph_use::COLOR, black );
	graphics::graph_reads ( frame, read, picture, graphics::graph_use::COPY_SOURCE );
	graphics::graph_keep ( frame, read );

	uint64_t ticket = 0;
	stock::list < uint8_t > pixels;

	pixels.resize ( 32 * 32 * 4 );
	report.expect ( graph_run_frame ( frame, on, ticket ), "the frame compiles and records" );
	report.expect ( gpu::read ( on, copy.to, ticket, 0, pixels.data ( ), pixels.count ( ), true ), "the transient picture is read back" );

	int32_t right = 0;

	for ( int32_t y = 0; y < 32; y++ ) {

		for ( int32_t x = 0; x < 32; x++ ) {

			bool red = pixels [ ( y * 32 + x ) * 4 ] == 255;

			if ( x != y && x != y - 1 && x != y + 1 )
				right += ( x < y ) == red ? 1 : 0;

		}

	}

	report.same ( right, 32 * 32 - 32 * 3 + 2, "the triangle drawn into the transient texture covers the lower-left half" );
	gpu_triangle_kit_drop ( on, kit );
	gpu::buffer_destroy ( on, copy.to );
	graphics::graph_pool_drop ( pool, on );
	gpu::device_close ( on );

}

void tests::graph_tests ( suite& into ) {

	into.add ( "graph_culls_passes_nothing_uses", graph_culls_passes_nothing_uses );
	into.add ( "graph_reuses_memory_between_lifetimes", graph_reuses_memory_between_lifetimes );
	into.add ( "graph_picks_load_and_store_choices", graph_picks_load_and_store_choices );
	into.add ( "graph_refuses_bad_orders", graph_refuses_bad_orders );
	into.add ( "graph_draws_through_a_transient_texture", graph_draws_through_a_transient_texture );

}