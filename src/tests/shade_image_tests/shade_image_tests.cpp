#include "tests/shade_image_tests/shade_image_tests.h"
#include "tests/gpu_drawing_tests/gpu_drawing_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "gpu/vulkan/vulkan_device/vulkan_device.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_resources_tests/gpu_resources_tests.h"
#include "tests/shade_gpu_tests/shade_gpu_tests.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const char* const tests::shade_image_write_source =
	"[pass] image2d < rgba8 > colors;\n"
	"[pass] image2d < r32f > heights;\n"
	"[pass] image3d < rgba16f > fog;\n"
	"\n"
	"compute ( 8, 8, 1 ) void run ( uint3 thread : thread_id ) {\n"
	"\tint2 at = int2 ( thread.xy );\n"
	"\tstore ( colors, at, float4 ( float ( at.x ) / 15.0, float ( at.y ) / 15.0, 0.2, 1 ) );\n"
	"\tstore ( colors, at + int2 ( 16, 0 ), float4 ( 1 ) );\n"
	"\tstore ( heights, at, float4 ( float ( at.x + at.y * 16 ), 0, 0, 0 ) );\n"
	"\tfor ( int z = 0; z < 5; z++ )\n"
	"\t\tstore ( fog, int3 ( at, z ), float4 ( float ( z ) * 0.5, float ( at.x ), 0, 0 ) );\n"
	"}\n";

constinit const char* const tests::shade_image_read_source =
	"[pass] texture2d colors;\n"
	"[pass] image2d < r32f > heights;\n"
	"[pass] image3d < rgba16f > fog;\n"
	"[pass] image2d < rgba32f > sums;\n"
	"\n"
	"compute ( 8, 8, 1 ) void run ( uint3 thread : thread_id ) {\n"
	"\tint2 at = int2 ( thread.xy );\n"
	"\tfloat right = load ( heights, int2 ( ( at.x + 1 ) % 16, at.y ) ).x;\n"
	"\tfloat4 thick = float4 ( 0 );\n"
	"\tfor ( int z = 0; z < size ( fog ).z; z++ )\n"
	"\t\tthick += load ( fog, int3 ( at, z ) );\n"
	"\tstore ( sums, at, float4 ( right, thick.x, thick.y, load ( colors, at, 0 ).r * 15.0 ) );\n"
	"}\n";

bool tests::shade_image_run ( check& report, gpu::device on, float* sums, uint8_t* colors ) {

	const char* sources [ 2 ] = { shade_image_write_source, shade_image_read_source };
	const char* names [ 4 ] = { "colors", "heights", "fog", "sums" };
	const gpu::format formats [ 4 ] = { gpu::format::RGBA8_UNORM, gpu::format::R32_FLOAT, gpu::format::RGBA16_FLOAT, gpu::format::RGBA32_FLOAT };
	gpu::texture pictures [ 4 ];
	gpu::shader programs [ 2 ];
	gpu::bind_layout layouts [ 2 ] [ 4 ];
	gpu::bind_set sets [ 2 ];
	gpu::pipeline pipes [ 2 ];
	bool fine = true;

	for ( int32_t i = 0; i < 4; i++ ) {

		gpu::texture_desc desc;

		desc.kind = i == 2 ? gpu::texture_kind::VOLUME : gpu::texture_kind::FLAT;
		desc.pixels = formats [ i ];
		desc.width = SHADE_IMAGE_SIZE;
		desc.height = SHADE_IMAGE_SIZE;
		desc.depth = i == 2 ? SHADE_IMAGE_DEPTH : 1;
		desc.uses = GPU_TEXTURE_STORAGE | GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_SOURCE;
		desc.name = names [ i ];
		pictures [ i ] = gpu::texture_make ( on, desc );
		fine = fine && pictures [ i ].value != 0;

	}

	for ( int32_t p = 0; p < 2; p++ ) {

		shade::result compiled;
		const shade::reflection* stage = &compiled.reflect;
		gpu::pipeline_desc desc;
		gpu::bind_item items [ 4 ];
		int32_t count = 0;

		fine = shade_gpu_compile ( sources [ p ], "run", nullptr, 0, compiled ) && fine;

		for ( const shade::error& each : compiled.errors )
			report.expect ( false, each.message.get ( ) );

		if ( !fine )
			break;

		fine = shade_gpu_layouts ( on, &stage, 1, layouts [ p ] );
		programs [ p ] = shade_gpu_shader ( on, compiled );

		for ( const shade::resource& each : compiled.reflect.resources ) {

			items [ count ].slot = each.binding;

			for ( int32_t i = 0; i < 4; i++ )
				if ( each.name == names [ i ] )
					items [ count ].picture = gpu::texture_view ( on, pictures [ i ] );

			count++;

		}

		desc.compute = programs [ p ];
		desc.layout_count = 2;
		desc.layouts [ 0 ] = layouts [ p ] [ 0 ];
		desc.layouts [ 1 ] = layouts [ p ] [ 1 ];
		desc.name = "images";
		pipes [ p ] = gpu::pipeline_make ( on, desc );
		sets [ p ] = gpu::bind_set_make ( on, layouts [ p ] [ 1 ], items, count );
		fine = fine && pipes [ p ].value != 0 && sets [ p ].value != 0;

	}

	report.expect ( fine, "both shaders compile and take their images" );

	const int64_t sum_bytes = SHADE_IMAGE_SIZE * SHADE_IMAGE_SIZE * 16;
	const int64_t color_bytes = SHADE_IMAGE_SIZE * SHADE_IMAGE_SIZE * 4;
	gpu::buffer back = gpu_readback_buffer ( on, sum_bytes + color_bytes );

	if ( fine ) {

		gpu::texture_copy region;

		region.width = SHADE_IMAGE_SIZE;
		region.height = SHADE_IMAGE_SIZE;
		gpu::frame_begin ( on );

		gpu::commands list = gpu::commands_begin ( on );

		for ( int32_t p = 0; p < 2; p++ )
			fine = fine && gpu::pipeline_set ( list, pipes [ p ] ) && gpu::bind_set_use ( list, 1, sets [ p ] ) && gpu::dispatch ( list, SHADE_IMAGE_SIZE / 8, SHADE_IMAGE_SIZE / 8, 1 );

		fine = fine && gpu::copy_to_buffer ( list, pictures [ 3 ], back, region );
		region.buffer_offset = sum_bytes;
		fine = fine && gpu::copy_to_buffer ( list, pictures [ 0 ], back, region );

		uint64_t ticket = gpu::commands_submit ( on, list );

		gpu::frame_end ( on );
		fine = fine && gpu::read ( on, back, ticket, 0, sums, sum_bytes, true ) && gpu::read ( on, back, ticket, sum_bytes, colors, color_bytes, true );
		report.expect ( fine, "one shader writes the images, the next reads them" );

		if ( gpu::devices_now.open->backend == gpu::backend_kind::VULKAN )
			report.same ( static_cast < int64_t > ( gpu_texture_layout ( pictures [ 1 ] ) ), static_cast < int64_t > ( VULKAN_LAYOUT_SHADER_READ ), "the layout of a picture one shader wrote and the next read" );

	}

	gpu::buffer_destroy ( on, back );

	for ( int32_t p = 0; p < 2; p++ ) {

		gpu::bind_set_destroy ( on, sets [ p ] );
		gpu::pipeline_destroy ( on, pipes [ p ] );
		gpu::shader_destroy ( on, programs [ p ] );

		for ( gpu::bind_layout layout : layouts [ p ] )
			gpu::bind_layout_destroy ( on, layout );

	}

	for ( gpu::texture picture : pictures )
		gpu::texture_destroy ( on, picture );

	return fine;

}

void tests::shade_image_check ( check& report, const float* sums, const uint8_t* colors, const char* where ) {

	int32_t wrong_sums = 0;
	int32_t wrong_colors = 0;

	for ( int32_t y = 0; y < SHADE_IMAGE_SIZE; y++ ) {

		for ( int32_t x = 0; x < SHADE_IMAGE_SIZE; x++ ) {

			const float* sum = sums + ( y * SHADE_IMAGE_SIZE + x ) * 4;
			const uint8_t* color = colors + ( y * SHADE_IMAGE_SIZE + x ) * 4;
			float right = static_cast < float > ( ( x + 1 ) % SHADE_IMAGE_SIZE + y * SHADE_IMAGE_SIZE );

			if ( sum [ 0 ] != right || sum [ 1 ] != 3.0f || sum [ 2 ] != static_cast < float > ( x * 4 ) || stock::abs ( sum [ 3 ] - static_cast < float > ( x ) ) > 0.0001f )
				wrong_sums++;

			if ( color [ 0 ] != x * 17 || color [ 1 ] != y * 17 || color [ 2 ] != 51 || color [ 3 ] != 255 )
				wrong_colors++;

		}

	}

	report.same ( wrong_sums, 0, stock::writer ( ).add ( where ).add ( ": every texel holds its right neighbor's height, a half, one and one and a half summed over the depth, and its own red" ).take ( ).get ( ) );
	report.same ( wrong_colors, 0, stock::writer ( ).add ( where ).add ( ": the colors are stored in 8 bits, and what is written past an edge goes nowhere" ).take ( ).get ( ) );

}

void tests::shade_images_are_written_and_read_on_the_processor ( check& report ) {

	float sums [ SHADE_IMAGE_SIZE * SHADE_IMAGE_SIZE * 4 ] = { };
	uint8_t colors [ SHADE_IMAGE_SIZE * SHADE_IMAGE_SIZE * 4 ] = { };
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	if ( shade_image_run ( report, on, sums, colors ) )
		shade_image_check ( report, sums, colors, "processor" );

	gpu::device_close ( on );

}

void tests::shade_images_are_written_and_read_on_the_graphics_card ( check& report ) {

	float sums [ SHADE_IMAGE_SIZE * SHADE_IMAGE_SIZE * 4 ] = { };
	uint8_t colors [ SHADE_IMAGE_SIZE * SHADE_IMAGE_SIZE * 4 ] = { };
	gpu_session session;

	if ( !gpu_begin ( "shade_images_are_written_and_read_on_the_graphics_card", report, session ) )
		return;

	if ( shade_image_run ( report, session.device, sums, colors ) )
		shade_image_check ( report, sums, colors, "graphics card" );

	gpu_end ( session );

}

void tests::shade_image_tests ( suite& into ) {

	into.add ( "shade_images_are_written_and_read_on_the_processor", shade_images_are_written_and_read_on_the_processor );
	into.add ( "shade_images_are_written_and_read_on_the_graphics_card", shade_images_are_written_and_read_on_the_graphics_card );

}