#include "tests/picture_kinds_tests/picture_kinds_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_resources_tests/gpu_resources_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/shade_gpu_tests/shade_gpu_tests.h"
#include "gpu/drawing/drawing.h"
#include "gpu/frames/frames.h"
#include "shade/processor/pictures/pictures.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const char* const tests::picture_kinds_source =
	"[pass] texture2d_array pages;\n"
	"[pass] texture3d fog;\n"
	"[pass] texture_cube room;\n"
	"[pass] texture_cube_array rooms;\n"
	"[pass] sampler soft;\n"
	"[pass] image2d < rgba32f > found;\n"
	"\n"
	"compute ( 8, 8, 1 ) void run ( uint3 thread : thread_id ) {\n"
	"\tfloat2 at = ( float2 ( thread.xy ) + 0.5 ) / 32.0;\n"
	"\tfloat around = at.x * 6.2831853;\n"
	"\tfloat up = at.y * 3.1415927;\n"
	"\tfloat3 way = float3 ( cos ( around ) * sin ( up ), cos ( up ), sin ( around ) * sin ( up ) );\n"
	"\tfloat a = sample_level ( pages, soft, float3 ( at, 2.0 ), 0.0 ).r;\n"
	"\tfloat b = sample_level ( fog, soft, float3 ( at, 0.5 ), 0.0 ).r;\n"
	"\tfloat c = sample_level ( room, soft, way, 0.0 ).r;\n"
	"\tfloat d = sample_level ( rooms, soft, float4 ( way, 1.0 ), 0.0 ).r;\n"
	"\tstore ( found, int2 ( thread.xy ), float4 ( a, b, c, d ) );\n"
	"}\n";

gpu::texture tests::picture_kinds_make ( gpu::device on, gpu::commands list, gpu::texture_kind kind, int32_t layers, int32_t depth, const char* name ) {

	gpu::texture_desc desc;
	gpu::texture_copy region;

	desc.kind = kind;
	desc.pixels = gpu::format::R32_FLOAT;
	desc.width = 4;
	desc.height = 4;
	desc.depth = depth;
	desc.layers = layers;
	desc.name = name;
	region.width = 4;
	region.height = 4;
	region.depth = depth;
	region.layers = layers;

	gpu::texture made = gpu::texture_make ( on, desc );
	gpu::upload_slice room = gpu::upload ( on, 64 * layers * depth );
	float* values = reinterpret_cast < float* > ( room.write );

	if ( !made.value || !values )
		return made;

	for ( int32_t i = 0; i < 16 * layers * depth; i++ )
		values [ i ] = static_cast < float > ( i / 16 * 100 + i % 4 + i / 4 % 4 * 10 );

	region.buffer_offset = room.offset;
	gpu::copy_to_texture ( list, room.from, made, region );

	return made;

}

bool tests::picture_kinds_run ( check& report, gpu::device on, float* out ) {

	const char* names [ 6 ] = { "pages", "fog", "room", "rooms", "soft", "found" };
	shade::result compiled;
	const shade::reflection* stage = &compiled.reflect;
	gpu::bind_layout layouts [ 4 ];
	gpu::bind_item items [ 6 ];
	gpu::texture pictures [ 5 ];
	gpu::texture_desc found;
	gpu::sampler_desc soft;
	gpu::texture_copy region;
	gpu::pipeline_desc desc;

	if ( !report.expect ( shade_gpu_compile ( picture_kinds_source, "run", nullptr, 0, compiled ), "a shader that reads every kind of picture compiles" ) )
		return false;

	bool fine = shade_gpu_layouts ( on, &stage, 1, layouts );
	gpu::shader program = shade_gpu_shader ( on, compiled );

	soft.u = gpu::address::CLAMP;
	soft.v = gpu::address::CLAMP;
	soft.w = gpu::address::CLAMP;
	found.pixels = gpu::format::RGBA32_FLOAT;
	found.width = PICTURE_KINDS_SIZE;
	found.height = PICTURE_KINDS_SIZE;
	found.uses = GPU_TEXTURE_STORAGE | GPU_TEXTURE_COPY_SOURCE;

	gpu::sampler filter = gpu::sampler_make ( on, soft );
	gpu::buffer back = gpu_readback_buffer ( on, PICTURE_KINDS_BYTES );

	gpu::frame_begin ( on );

	gpu::commands list = gpu::commands_begin ( on );

	pictures [ 0 ] = picture_kinds_make ( on, list, gpu::texture_kind::FLAT_ARRAY, 3, 1, "pages" );
	pictures [ 1 ] = picture_kinds_make ( on, list, gpu::texture_kind::VOLUME, 1, 4, "fog" );
	pictures [ 2 ] = picture_kinds_make ( on, list, gpu::texture_kind::CUBE, 6, 1, "room" );
	pictures [ 3 ] = picture_kinds_make ( on, list, gpu::texture_kind::CUBE_ARRAY, 12, 1, "rooms" );
	pictures [ 4 ] = gpu::texture_make ( on, found );

	for ( int32_t r = 0; r < compiled.reflect.resources.count ( ); r++ ) {

		const shade::resource& each = compiled.reflect.resources [ r ];

		items [ r ].slot = each.binding;

		for ( int32_t i = 0; i < 6; i++ )
			if ( i != 4 && each.name == names [ i ] )
				items [ r ].picture = gpu::texture_view ( on, pictures [ i == 5 ? 4 : i ] );

		if ( each.name == names [ 4 ] )
			items [ r ].filter = filter;

	}

	desc.compute = program;
	desc.layout_count = 2;
	desc.layouts [ 0 ] = layouts [ 0 ];
	desc.layouts [ 1 ] = layouts [ 1 ];
	desc.name = "picture kinds";

	gpu::pipeline pipe = gpu::pipeline_make ( on, desc );
	gpu::bind_set set = gpu::bind_set_make ( on, layouts [ 1 ], items, compiled.reflect.resources.count ( ) );

	region.width = PICTURE_KINDS_SIZE;
	region.height = PICTURE_KINDS_SIZE;
	fine = fine && gpu::pipeline_set ( list, pipe ) && gpu::bind_set_use ( list, 1, set ) && gpu::dispatch ( list, PICTURE_KINDS_SIZE / 8, PICTURE_KINDS_SIZE / 8, 1 );
	fine = fine && gpu::copy_to_buffer ( list, pictures [ 4 ], back, region );

	uint64_t ticket = gpu::commands_submit ( on, list );

	gpu::frame_end ( on );
	fine = fine && gpu::read ( on, back, ticket, 0, out, PICTURE_KINDS_BYTES, true );
	gpu::buffer_destroy ( on, back );
	gpu::bind_set_destroy ( on, set );
	gpu::pipeline_destroy ( on, pipe );
	gpu::shader_destroy ( on, program );
	gpu::sampler_destroy ( on, filter );

	for ( gpu::bind_layout layout : layouts )
		gpu::bind_layout_destroy ( on, layout );

	for ( gpu::texture picture : pictures )
		gpu::texture_destroy ( on, picture );

	return report.expect ( fine, "and reads an array, a volume, a cube and an array of cubes" );

}

void tests::picture_kinds_read_arrays_volumes_and_cubes ( check& report ) {

	float found [ PICTURE_KINDS_SIZE * PICTURE_KINDS_SIZE * 4 ] = { };
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && picture_kinds_run ( report, on, found ) ) {

		int32_t wrong = 0;

		for ( int32_t i = 0; i < PICTURE_KINDS_SIZE * PICTURE_KINDS_SIZE; i++ ) {

			float x = stock::min ( stock::max ( ( i % PICTURE_KINDS_SIZE + 0.5f ) / 8.0f - 0.5f, 0.0f ), 3.0f );
			float y = stock::min ( stock::max ( ( i / PICTURE_KINDS_SIZE + 0.5f ) / 8.0f - 0.5f, 0.0f ), 3.0f );

			if ( stock::abs ( found [ i * 4 ] - ( 200.0f + x + y * 10.0f ) ) > 0.001f || stock::abs ( found [ i * 4 + 1 ] - ( 150.0f + x + y * 10.0f ) ) > 0.001f || stock::abs ( found [ i * 4 + 3 ] - found [ i * 4 + 2 ] - 600.0f ) > 0.001f )
				wrong++;

		}

		report.same ( wrong, 0, "the third page, halfway between the second and third slice, and the second cube are read with their pixels blended" );

	}

	gpu::device_close ( on );

}

void tests::picture_kinds_join_the_faces_of_a_cube ( check& report ) {

	const int32_t from [ 4 ] [ 3 ] = { { 0, -1, 1 }, { 0, 4, 2 }, { 2, 1, 4 }, { 5, 2, -1 } };
	const int32_t to [ 4 ] [ 3 ] = { { 4, 3, 1 }, { 5, 0, 2 }, { 4, 1, 0 }, { 2, 1, 0 } };

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t face = from [ i ] [ 0 ];
		int32_t x = from [ i ] [ 1 ];
		int32_t y = from [ i ] [ 2 ];

		shade::processor_cube_beside ( 4, face, x, y );
		report.expect ( face == to [ i ] [ 0 ] && x == to [ i ] [ 1 ] && y == to [ i ] [ 2 ], stock::writer ( ).add ( "past the edge of face " ).number ( from [ i ] [ 0 ] ).add ( " lies pixel " ).number ( x ).letter ( ' ' ).number ( y ).add ( " of face " ).number ( face ).get ( ) );

	}

}

void tests::picture_kinds_match_on_the_graphics_card ( check& report ) {

	float expected [ PICTURE_KINDS_SIZE * PICTURE_KINDS_SIZE * 4 ] = { };
	float found [ PICTURE_KINDS_SIZE * PICTURE_KINDS_SIZE * 4 ] = { };
	gpu_session session;
	gpu::device on = reference_device_open ( report );
	bool fine = gpu::device_valid ( on ) && picture_kinds_run ( report, on, expected );

	gpu::device_close ( on );

	if ( !fine || !gpu_begin ( "picture_kinds_match_on_the_graphics_card", report, session ) )
		return;

	if ( picture_kinds_run ( report, session.device, found ) ) {

		float worst = 0.0f;

		for ( int32_t i = 0; i < PICTURE_KINDS_SIZE * PICTURE_KINDS_SIZE * 4; i++ )
			worst = stock::max ( worst, stock::abs ( found [ i ] - expected [ i ] ) );

		report.expect ( worst <= 4.0f, stock::writer ( ).add ( "all four kinds match the processor, with weights in steps of 1/256, over the seams of a cube too: at most " ).fixed ( worst, 2 ).add ( " of 1100 apart" ).get ( ) );

	}

	gpu_end ( session );

}

void tests::picture_kinds_tests ( suite& into ) {

	into.add ( "picture_kinds_read_arrays_volumes_and_cubes", picture_kinds_read_arrays_volumes_and_cubes );
	into.add ( "picture_kinds_join_the_faces_of_a_cube", picture_kinds_join_the_faces_of_a_cube );
	into.add ( "picture_kinds_match_on_the_graphics_card", picture_kinds_match_on_the_graphics_card );

}