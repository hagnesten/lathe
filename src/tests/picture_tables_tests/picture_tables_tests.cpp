#include "tests/picture_tables_tests/picture_tables_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_resources_tests/gpu_resources_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/shade_gpu_tests/shade_gpu_tests.h"
#include "gpu/drawing/drawing.h"
#include "gpu/frames/frames.h"
#include "stock/strings/writer/writer.h"

constinit const char* const tests::picture_tables_source =
	"[pass] texture2d pictures [ 1024 ];\n"
	"[pass] sampler soft;\n"
	"[pass] image2d < r32f > found;\n"
	"[own] uint which;\n"
	"[own] float4 untouched;\n"
	"\n"
	"float wide ( ) {\n"
	"\treturn float ( size ( pictures [ which ] ).x ) + untouched.x + untouched.w;\n"
	"}\n"
	"\n"
	"compute ( 8, 8, 1 ) void run ( uint3 thread : thread_id ) {\n"
	"\tuint column = thread.x % 3u;\n"
	"\twhich = column == 0u ? 0u : column == 1u ? 7u : 1023u;\n"
	"\tfloat2 at = ( float2 ( thread.xy ) + 0.5 ) / 32.0;\n"
	"\tfloat value = sample_level ( pictures [ which ], soft, at, 0.0 ).r + load ( pictures [ which ], int2 ( 0 ), 0 ).r;\n"
	"\tstore ( found, int2 ( thread.xy ), float4 ( value + wide ( ), 0, 0, 0 ) );\n"
	"}\n";

bool tests::picture_tables_run ( check& report, gpu::device on, float* first, float* second ) {

	const int32_t places [ 4 ] = { 0, 7, 1023, 7 };
	const int64_t bytes = PICTURE_TABLES_SIZE * PICTURE_TABLES_SIZE * 4;
	shade::result compiled;
	const shade::reflection* stage = &compiled.reflect;
	gpu::bind_layout layouts [ 4 ];
	gpu::bind_item items [ 2 ];
	gpu::texture pictures [ 4 ];
	gpu::texture_desc desc;
	gpu::pipeline_desc made;
	int32_t slot = -1;

	bool read = shade_gpu_compile ( picture_tables_source, "run", nullptr, 0, compiled );

	if ( !report.expect ( read, compiled.errors.empty ( ) ? "a shader with a table of 1024 pictures compiles" : compiled.errors [ 0 ].message.get ( ) ) )
		return false;

	bool fine = shade_gpu_layouts ( on, &stage, 1, layouts );
	gpu::shader program = shade_gpu_shader ( on, compiled );
	gpu::sampler filter = gpu::sampler_make ( on, gpu::sampler_desc ( ) );
	gpu::buffer back = gpu_readback_buffer ( on, bytes );

	desc.pixels = gpu::format::R32_FLOAT;
	desc.width = PICTURE_TABLES_SIZE;
	desc.height = PICTURE_TABLES_SIZE;
	desc.uses = GPU_TEXTURE_STORAGE | GPU_TEXTURE_COPY_SOURCE;

	gpu::texture found = gpu::texture_make ( on, desc );

	for ( const shade::resource& each : compiled.reflect.resources ) {

		if ( each.count > 1 )
			slot = each.binding;
		else if ( each.kind == shade::resource_kind::SAMPLER )
			items [ 0 ] = { each.binding, { }, 0, 0, { }, filter };
		else
			items [ 1 ] = { each.binding, { }, 0, 0, gpu::texture_view ( on, found ), { } };

	}

	made.compute = program;
	made.layout_count = 2;
	made.layouts [ 0 ] = layouts [ 0 ];
	made.layouts [ 1 ] = layouts [ 1 ];
	made.name = "picture tables";

	gpu::pipeline pipe = gpu::pipeline_make ( on, made );
	gpu::bind_set set = gpu::bind_set_make ( on, layouts [ 1 ], items, 2 );

	fine = fine && set.value != 0 && pipe.value != 0;

	for ( int32_t frame = 0; fine && frame < 2; frame++ ) {

		gpu::texture_copy region;

		region.width = PICTURE_TABLES_SIZE;
		region.height = PICTURE_TABLES_SIZE;
		gpu::frame_begin ( on );

		gpu::commands list = gpu::commands_begin ( on );

		for ( int32_t i = frame * 3; i < 3 + frame; i++ ) {

			float value = static_cast < float > ( ( i + 1 ) * 10 );

			desc.width = i + 1;
			desc.height = 1;
			desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
			pictures [ i ] = gpu::texture_make ( on, desc );

			float row [ 4 ] = { value, value, value, value };

			fine = fine && gpu::upload_to_texture ( list, pictures [ i ], 0, 0, row, desc.width * 4 );
			fine = fine && gpu::bind_table_put ( on, set, slot, places [ i ], gpu::texture_view ( on, pictures [ i ] ) );

		}

		fine = fine && gpu::pipeline_set ( list, pipe ) && gpu::bind_set_use ( list, 1, set ) && gpu::dispatch ( list, PICTURE_TABLES_SIZE / 8, PICTURE_TABLES_SIZE / 8, 1 );
		fine = fine && gpu::copy_to_buffer ( list, found, back, region );

		uint64_t ticket = gpu::commands_submit ( on, list );

		gpu::frame_end ( on );
		fine = fine && gpu::read ( on, back, ticket, 0, frame == 0 ? first : second, bytes, true );

	}

	report.expect ( !gpu::bind_table_put ( on, set, slot, PICTURE_TABLES_PLACES, gpu::texture_view ( on, pictures [ 0 ] ) ) && !gpu::bind_table_put ( on, set, slot + 1, 0, gpu::texture_view ( on, pictures [ 0 ] ) ), "a place past its end and a slot that is no table are refused" );
	gpu::buffer_destroy ( on, back );
	gpu::bind_set_destroy ( on, set );
	gpu::pipeline_destroy ( on, pipe );
	gpu::shader_destroy ( on, program );
	gpu::sampler_destroy ( on, filter );
	gpu::texture_destroy ( on, found );

	for ( gpu::bind_layout layout : layouts )
		gpu::bind_layout_destroy ( on, layout );

	for ( gpu::texture picture : pictures )
		gpu::texture_destroy ( on, picture );

	return report.expect ( fine, "and runs with three of its places filled, one of them changed between two frames" );

}

int32_t tests::picture_tables_wrong ( const float* found, float middle ) {

	int32_t wrong = 0;

	for ( int32_t i = 0; i < PICTURE_TABLES_SIZE * PICTURE_TABLES_SIZE; i++ ) {

		int32_t column = i % PICTURE_TABLES_SIZE % 3;
		float expected = column == 0 ? 21.0f : column == 1 ? middle : 63.0f;

		wrong += found [ i ] != expected ? 1 : 0;

	}

	return wrong;

}

void tests::picture_tables_pick_by_number ( check& report ) {

	float first [ PICTURE_TABLES_SIZE * PICTURE_TABLES_SIZE ] = { };
	float second [ PICTURE_TABLES_SIZE * PICTURE_TABLES_SIZE ] = { };
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && picture_tables_run ( report, on, first, second ) ) {

		report.same ( picture_tables_wrong ( first, 42.0f ), 0, "neighbors read places 0, 7 and 1023, each with its own size" );
		report.same ( picture_tables_wrong ( second, 84.0f ), 0, "and the picture put in place 7 since then" );

	}

	gpu::device_close ( on );

}

void tests::picture_tables_say_what_is_wrong ( check& report ) {

	const char* sources [ 3 ] = {
		"[pass] sampler many [ 4 ];\ncompute ( 1, 1, 1 ) void run ( ) { }\n",
		"[pass] texture2d many [ 4 ] [ 4 ];\ncompute ( 1, 1, 1 ) void run ( ) { }\n",
		"[pass] texture2d many [ 4 ];\n[pass] image2d < r32f > out_to;\ncompute ( 1, 1, 1 ) void run ( ) { store ( out_to, int2 ( 0 ), load ( many [ 4 ], int2 ( 0 ), 0 ) ); }\n"
	};
	const char* said [ 3 ] = { "a table holds one row of textures", "a table holds one row of textures", "index 4 is outside" };

	for ( int32_t i = 0; i < 3; i++ ) {

		shade::result compiled;

		shade_gpu_compile ( sources [ i ], "run", nullptr, 0, compiled );
		report.expect ( compiled.errors.count ( ) == 1 && compiled.errors [ 0 ].message.find ( said [ i ] ) >= 0, compiled.errors.empty ( ) ? "a mistake with a table is told" : compiled.errors [ 0 ].message.get ( ) );

	}

}

void tests::picture_tables_match_on_the_graphics_card ( check& report ) {

	float first [ PICTURE_TABLES_SIZE * PICTURE_TABLES_SIZE ] = { };
	float second [ PICTURE_TABLES_SIZE * PICTURE_TABLES_SIZE ] = { };
	gpu_session session;

	if ( !gpu_begin ( "picture_tables_match_on_the_graphics_card", report, session ) )
		return;

	if ( picture_tables_run ( report, session.device, first, second ) )
		report.expect ( picture_tables_wrong ( first, 42.0f ) == 0 && picture_tables_wrong ( second, 84.0f ) == 0, "the graphics card reads the same places of the table, changed while it was bound" );

	gpu_end ( session );

}

void tests::picture_tables_tests ( suite& into ) {

	into.add ( "picture_tables_pick_by_number", picture_tables_pick_by_number );
	into.add ( "picture_tables_say_what_is_wrong", picture_tables_say_what_is_wrong );
	into.add ( "picture_tables_match_on_the_graphics_card", picture_tables_match_on_the_graphics_card );

}