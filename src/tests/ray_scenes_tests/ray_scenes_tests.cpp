#include "tests/ray_scenes_tests/ray_scenes_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_resources_tests/gpu_resources_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/shade_gpu_tests/shade_gpu_tests.h"
#include "gpu/drawing/drawing.h"
#include "gpu/frames/frames.h"
#include "stock/math/scalar/scalar.h"

constinit const char* const tests::ray_scenes_source =
	"[pass] ray_scene around;\n"
	"[pass] image2d < rgba32f > found;\n"
	"\n"
	"compute ( 8, 8, 1 ) void run ( uint3 thread : thread_id ) {\n"
	"\tfloat3 over = float3 ( float ( thread.x ) * 0.24 - 1.75, 10.0, float ( thread.y ) * 0.24 - 1.8 );\n"
	"\tfloat3 under = float3 ( over.x, -1.0, over.z );\n"
	"\tfloat3 down = float3 ( 0.0, -1.0, 0.0 );\n"
	"\tuint4 hit = trace ( around, over, 0.0, down, 100.0 );\n"
	"\tuint4 past = trace ( around, over, 9.0, down, 100.0 );\n"
	"\tuint4 none = trace ( around, over, 0.0, -down, 100.0 );\n"
	"\tfloat4 made = float4 ( as_float ( hit.x ), float ( hit.y ), float ( hit.z ), float ( hit.w & 65535u ) / 65535.0 );\n"
	"\tmade.y += past.y == 0u ? 0.0 : 100.0;\n"
	"\tmade.y += none.y == 0xFFFFFFFFu ? 0.0 : 1000.0;\n"
	"\tmade.w += blocked ( around, under, 0.0, -down, 0.5 ) ? 10.0 : 0.0;\n"
	"\tmade.w += blocked ( around, under, 0.0, -down, 1.5 ) ? 20.0 : 0.0;\n"
	"\tstore ( found, int2 ( thread.xy ), made );\n"
	"}\n";

gpu::buffer tests::ray_scenes_buffer ( gpu::device on, const char* name, int64_t bytes ) {

	gpu::buffer_desc desc;

	desc.size = bytes;
	desc.uses = GPU_BUFFER_VERTEX | GPU_BUFFER_INDEX | GPU_BUFFER_RAYS | GPU_BUFFER_COPY_TARGET;
	desc.name = name;

	return gpu::buffer_make ( on, desc );

}

bool tests::ray_scenes_run ( check& report, gpu::device on, ray_scenes_found& found ) {

	const float floor_points [ 12 ] = { -2, 0, -2, 2, 0, -2, 2, 0, 2, -2, 0, 2 };
	const uint32_t floor_indices [ 6 ] = { 0, 1, 2, 0, 2, 3 };
	const float leaf_points [ 20 ] = { 9, 9, 9, 9, 9, 0, 0, 0, 7, 7, 1, 0, 0, 7, 7, 0, 0, 1, 7, 7 };
	const uint16_t leaf_indices [ 4 ] = { 5, 0, 1, 2 };
	shade::result compiled;
	const shade::reflection* stage = &compiled.reflect;
	gpu::bind_layout layouts [ 4 ];
	gpu::bind_item items [ 2 ];
	gpu::pipeline_desc made;
	gpu::texture_desc picture;
	gpu::ray_mesh_desc shapes [ 2 ];
	gpu::ray_item placed [ 2 ];
	bool read = shade_gpu_compile ( ray_scenes_source, "run", nullptr, 0, compiled );

	if ( !report.expect ( read, compiled.errors.empty ( ) ? "a shader that sends rays compiles" : compiled.errors [ 0 ].message.get ( ) ) )
		return false;

	bool fine = shade_gpu_layouts ( on, &stage, 1, layouts );
	gpu::shader program = shade_gpu_shader ( on, compiled );
	gpu::buffer back = gpu_readback_buffer ( on, sizeof ( found.first ) );
	gpu::buffer data [ 4 ] = { ray_scenes_buffer ( on, "floor points", sizeof ( floor_points ) ), ray_scenes_buffer ( on, "floor indices", sizeof ( floor_indices ) ), ray_scenes_buffer ( on, "leaf points", sizeof ( leaf_points ) ), ray_scenes_buffer ( on, "leaf indices", sizeof ( leaf_indices ) ) };
	gpu::ray_scene around = gpu::ray_scene_make ( on, 8, "around" );

	picture.pixels = gpu::format::RGBA32_FLOAT;
	picture.width = RAY_SCENES_WIDE;
	picture.height = RAY_SCENES_WIDE;
	picture.uses = GPU_TEXTURE_STORAGE | GPU_TEXTURE_COPY_SOURCE;

	gpu::texture into = gpu::texture_make ( on, picture );

	shapes [ 0 ].points = data [ 0 ];
	shapes [ 0 ].point_count = 4;
	shapes [ 0 ].indices = data [ 1 ];
	shapes [ 0 ].index_count = 6;
	shapes [ 1 ].points = data [ 2 ];
	shapes [ 1 ].points_offset = 20;
	shapes [ 1 ].point_bytes = 20;
	shapes [ 1 ].point_count = 3;
	shapes [ 1 ].indices = data [ 3 ];
	shapes [ 1 ].indices_offset = 2;
	shapes [ 1 ].index_count = 3;
	shapes [ 1 ].wide = false;

	for ( const shade::resource& each : compiled.reflect.resources ) {

		gpu::bind_item& item = items [ each.kind == shade::resource_kind::RAY_SCENE ? 0 : 1 ];

		item.slot = each.binding;

		if ( each.kind == shade::resource_kind::RAY_SCENE )
			item.rays = around;
		else
			item.picture = gpu::texture_view ( on, into );

	}

	made.compute = program;
	made.layout_count = 2;
	made.layouts [ 0 ] = layouts [ 0 ];
	made.layouts [ 1 ] = layouts [ 1 ];
	made.name = "ray scenes";

	gpu::pipeline pipe = gpu::pipeline_make ( on, made );
	gpu::bind_set set = gpu::bind_set_make ( on, layouts [ 1 ], items, 2 );

	for ( int32_t i = 0; i < 2; i++ )
		placed [ i ].mesh = gpu::ray_mesh_make ( on, shapes [ i ] );

	fine = fine && set.value != 0 && pipe.value != 0 && placed [ 0 ].mesh.value != 0 && placed [ 1 ].mesh.value != 0;

	for ( int32_t frame = 0; fine && frame < 2; frame++ ) {

		const float turned [ 12 ] = { 0, 0, 2, 0, 0, 2, 0, frame == 0 ? 3.0f : 5.0f, -2, 0, 0, 0 };
		gpu::texture_copy region;

		for ( int32_t i = 0; i < 12; i++ )
			placed [ 1 ].place [ i ] = turned [ i ];

		region.width = RAY_SCENES_WIDE;
		region.height = RAY_SCENES_WIDE;
		gpu::frame_begin ( on );

		gpu::commands list = gpu::commands_begin ( on );

		if ( frame == 0 ) {

			report.expect ( !gpu::ray_scene_build ( list, around, placed, 2 ), "a scene of meshes that were never built is refused" );
			fine = gpu::upload_to_buffer ( list, data [ 0 ], 0, floor_points, sizeof ( floor_points ) ) && gpu::upload_to_buffer ( list, data [ 1 ], 0, floor_indices, sizeof ( floor_indices ) );
			fine = fine && gpu::upload_to_buffer ( list, data [ 2 ], 0, leaf_points, sizeof ( leaf_points ) ) && gpu::upload_to_buffer ( list, data [ 3 ], 0, leaf_indices, sizeof ( leaf_indices ) );
			fine = fine && gpu::ray_mesh_build ( list, placed [ 0 ].mesh ) && gpu::ray_mesh_build ( list, placed [ 1 ].mesh );

		}

		fine = fine && gpu::ray_scene_build ( list, around, placed, 2 );
		fine = fine && gpu::pipeline_set ( list, pipe ) && gpu::bind_set_use ( list, 1, set ) && gpu::dispatch ( list, RAY_SCENES_WIDE / 8, RAY_SCENES_WIDE / 8, 1 );
		fine = fine && gpu::copy_to_buffer ( list, into, back, region );

		uint64_t ticket = gpu::commands_submit ( on, list );

		gpu::frame_end ( on );
		fine = fine && gpu::read ( on, back, ticket, 0, frame == 0 ? found.first : found.second, sizeof ( found.first ), true );

	}

	gpu::ray_scene_destroy ( on, around );
	gpu::ray_mesh_destroy ( on, placed [ 0 ].mesh );
	gpu::ray_mesh_destroy ( on, placed [ 1 ].mesh );
	gpu::bind_set_destroy ( on, set );
	gpu::pipeline_destroy ( on, pipe );
	gpu::shader_destroy ( on, program );
	gpu::texture_destroy ( on, into );
	gpu::buffer_destroy ( on, back );

	for ( gpu::buffer each : data )
		gpu::buffer_destroy ( on, each );

	for ( gpu::bind_layout layout : layouts )
		gpu::bind_layout_destroy ( on, layout );

	report.same ( gpu::objects_alive ( on ), 0, "and nothing is left when it is all given back" );

	return report.expect ( fine, "two meshes are built, placed and traced in two frames" );

}

void tests::ray_scenes_check ( check& report, const float* found, float lift ) {

	int32_t wrong = 0;
	int32_t under = 0;
	float worst = 0.0f;

	for ( int32_t i = 0; i < RAY_SCENES_WIDE * RAY_SCENES_WIDE; i++ ) {

		const float* one = found + i * 4;
		float x = static_cast < float > ( i % RAY_SCENES_WIDE ) * 0.24f - 1.75f;
		float z = static_cast < float > ( i / RAY_SCENES_WIDE ) * 0.24f - 1.8f;
		bool leaf = x > 0.0f && z < 0.0f && x - z < 2.0f;
		float triangle = leaf || x > z ? 0.0f : 1.0f;

		worst = stock::max ( worst, stock::abs ( one [ 0 ] - ( leaf ? 10.0f - lift : 10.0f ) ) );
		under += leaf ? 1 : 0;

		if ( leaf )
			worst = stock::max ( worst, stock::abs ( one [ 3 ] - 20.0f + z * 0.5f ) );

		wrong += one [ 1 ] != ( leaf ? 1.0f : 0.0f ) || one [ 2 ] != triangle || one [ 3 ] < 20.0f || one [ 3 ] > 21.0f ? 1 : 0;

	}

	report.same ( wrong, 0, "each ray names the nearest item and triangle, passes what is nearer than its start, and is blocked only as far as it goes" );
	report.expect ( under > 20 && worst < 0.0001f, "and says how far it went and where in the triangle it ended" );

}

void tests::ray_scenes_find_the_nearest_triangle ( check& report ) {

	ray_scenes_found found;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && ray_scenes_run ( report, on, found ) ) {

		ray_scenes_check ( report, found.first, 3.0f );
		ray_scenes_check ( report, found.second, 5.0f );

	}

	gpu::device_close ( on );

}

void tests::ray_scenes_refuse_what_cannot_be_built ( check& report ) {

	gpu::device on = reference_device_open ( report );
	gpu::ray_mesh_desc desc;
	gpu::buffer_desc plain;

	desc.points = ray_scenes_buffer ( on, "points", 48 );
	desc.indices = ray_scenes_buffer ( on, "indices", 24 );
	desc.point_count = 4;
	desc.index_count = 6;
	plain.size = 48;
	plain.uses = GPU_BUFFER_VERTEX;

	gpu::ray_mesh right = gpu::ray_mesh_make ( on, desc );
	gpu::ray_mesh_desc wrong [ 5 ] = { desc, desc, desc, desc, desc };

	wrong [ 0 ].point_count = 5;
	wrong [ 1 ].index_count = 5;
	wrong [ 2 ].index_count = 9;
	wrong [ 3 ].points = gpu::buffer_make ( on, plain );
	wrong [ 4 ].indices_offset = 2;
	report.expect ( right.value != 0 && !gpu::ray_mesh_built ( on, right ), "a mesh for rays is made from points and indices, and waits to be built" );

	for ( const gpu::ray_mesh_desc& each : wrong )
		report.expect ( gpu::ray_mesh_make ( on, each ).value == 0, "but not when it reads past its buffers, splits a triangle or was not made for rays" );

	report.expect ( gpu::ray_scene_make ( on, 0, "none" ).value == 0 && gpu::ray_scene_make ( on, GPU_RAY_ITEMS_MOST + 1, "many" ).value == 0, "and a scene has room for one item at least and 65536 at most" );
	gpu::device_close ( on );

}

void tests::ray_scenes_say_what_is_wrong ( check& report ) {

	const char* sources [ 3 ] = {
		"[pass] texture2d around;\ncompute ( 1, 1, 1 ) void run ( ) { uint4 hit = trace ( around, float3 ( 0 ), 0.0, float3 ( 1 ), 1.0 ); }\n",
		"[pass] ray_scene around;\ncompute ( 1, 1, 1 ) void run ( ) { uint4 hit = trace ( around, float3 ( 0 ), float3 ( 1 ), 1.0 ); }\n",
		"[pass] ray_scene around [ 4 ];\ncompute ( 1, 1, 1 ) void run ( ) { }\n"
	};
	const char* said [ 3 ] = { "trace needs a ray_scene here, not texture2d", "takes 5", "a table holds one row of textures" };

	for ( int32_t i = 0; i < 3; i++ ) {

		shade::result compiled;

		shade_gpu_compile ( sources [ i ], "run", nullptr, 0, compiled );
		report.expect ( compiled.errors.count ( ) == 1 && compiled.errors [ 0 ].message.find ( said [ i ] ) >= 0, compiled.errors.empty ( ) ? "a mistake with rays is told" : compiled.errors [ 0 ].message.get ( ) );

	}

}

void tests::ray_scenes_match_on_the_graphics_card ( check& report ) {

	ray_scenes_found found;
	gpu_session session;

	if ( !gpu_begin ( "ray_scenes_match_on_the_graphics_card", report, session ) )
		return;

	if ( !gpu::device_features ( session.device ).ray_tracing )
		gpu_skipped ( "ray_scenes_match_on_the_graphics_card", "the device traces no rays" );
	else if ( ray_scenes_run ( report, session.device, found ) ) {

		ray_scenes_check ( report, found.first, 3.0f );
		ray_scenes_check ( report, found.second, 5.0f );

	}

	gpu_end ( session );

}

void tests::ray_scenes_tests ( suite& into ) {

	into.add ( "ray_scenes_find_the_nearest_triangle", ray_scenes_find_the_nearest_triangle );
	into.add ( "ray_scenes_refuse_what_cannot_be_built", ray_scenes_refuse_what_cannot_be_built );
	into.add ( "ray_scenes_say_what_is_wrong", ray_scenes_say_what_is_wrong );
	into.add ( "ray_scenes_match_on_the_graphics_card", ray_scenes_match_on_the_graphics_card );

}