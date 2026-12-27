#include "graphics/traced/meeting/meeting.h"
#include "graphics/facings/facings.h"
#include "graphics/liquids/liquids.h"
#include "graphics/meshes/meshes.h"
#include "graphics/paints/paints.h"
#include "graphics/shaders/shaders.h"
#include "graphics/traced/relighting/relighting.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::meeting_rays_source =
	"[draw] uniform met_knobs {\n"
	"\tfloat4 right;\n"
	"\tfloat4 up;\n"
	"\tfloat4 deep_by;\n"
	"\tfloat4 view;\n"
	"\tfloat4 eye;\n"
	"\tfloat4 size;\n"
	"\tfloat4 row;\n"
	"\tfloat4 sun;\n"
	"}\n"
	"\n"
	"[pass] texture2d met_deep;\n"
	"[pass] texture2d met_facing;\n"
	"\n"
	"float met_away ( float depth ) {\n"
	"\tfloat4 by = met_knobs.deep_by;\n"
	"\treturn ( by.x * depth + by.y ) / ( by.z * depth + by.w );\n"
	"}\n"
	"\n"
	"float2 met_chance ( uint2 at, uint turn ) {\n"
	"\tuint seed = ( at.x * 1973u + at.y * 9277u ) * 26699u;\n"
	"\tseed = ( seed ^ ( seed >> 15u ) ) * 2246822519u;\n"
	"\tseed = ( seed ^ ( seed >> 13u ) ) * 3266489917u;\n"
	"\tseed = seed ^ ( seed >> 16u );\n"
	"\tuint2 step = uint2 ( seed, seed * 48271u ) + uint2 ( 3242174889u, 2447445414u ) * turn;\n"
	"\treturn ( float2 ( step >> uint2 ( 8u ) ) + 0.5 ) / 16777216.0;\n"
	"}\n"
	"\n"
	"float2 met_even ( uint2 at, uint turn ) {\n"
	"\tuint2 spot = uint2 ( met_chance ( at, 0u ) * 1024.0 );\n"
	"\tuint second = 512u;\n"
	"\tfor ( uint i = 0u; i < 10u; i++ ) {\n"
	"\t\tif ( ( ( turn >> i ) & 1u ) == 1u )\n"
	"\t\t\tspot = spot ^ uint2 ( 512u >> i, second );\n"
	"\t\tsecond = second ^ ( second >> 1u );\n"
	"\t}\n"
	"\treturn ( float2 ( spot ) + 0.5 ) / 1024.0;\n"
	"}\n"
	"\n"
	"float3 met_looked ( int2 full, float depth, float3 flat, float2 even ) {\n"
	"\tfloat away = met_away ( depth );\n"
	"\tfloat2 on = ( float2 ( full ) + 0.5 ) / met_knobs.row.yz * 2.0 - 1.0;\n"
	"\tfloat2 across = ( float2 ( on.x, -on.y ) - met_knobs.view.xy ) * float2 ( met_knobs.right.w, met_knobs.up.w );\n"
	"\tbool flat_lens = met_knobs.view.z > 0.5;\n"
	"\tif ( !flat_lens )\n"
	"\t\tacross *= away;\n"
	"\tfloat3 look = met_knobs.right.xyz * across.x + met_knobs.up.xyz * across.y + cross ( met_knobs.up.xyz, met_knobs.right.xyz ) * away;\n"
	"\tif ( flat_lens )\n"
	"\t\treturn look;\n"
	"\tfloat2 slide = ( even * 2.0 - 1.0 ) * float2 ( met_knobs.right.w, met_knobs.up.w ) / met_knobs.row.yz * away;\n"
	"\tfloat3 beside = look + met_knobs.right.xyz * slide.x + met_knobs.up.xyz * slide.y;\n"
	"\treturn beside * clamp ( dot ( look, flat ) / min ( dot ( beside, flat ), -0.000001 ), 0.98, 1.02 );\n"
	"}\n";

constinit const char* const graphics::meeting_trace_source =
	"[pass] texture2d met_gloss;\n"
	"[pass] image2d < rgba32ui > met_hits;\n"
	"[pass] image2d < r32ui > met_ways;\n"
	"[pass] buffer < float4 > met_rows;\n"
	"\n"
	"uint4 met_whole ( float3 start, float3 way ) {\n"
	"\tfloat near = 0.0;\n"
	"\tuint4 hit = met_meet ( start, near, way, met_knobs.eye.w );\n"
	"\tfor ( uint i = 0u; i < 24u && hit.y != 4294967295u; i++ ) {\n"
	"\t\tif ( ( as_uint ( met_rows [ uint ( met_knobs.sun.y ) + hit.y * 14u + 11u ].w ) & 2u ) == 0u )\n"
	"\t\t\tbreak;\n"
	"\t\tnear = as_float ( hit.x ) * 1.00001 + 0.00005;\n"
	"\t\thit = met_meet ( start, near, way, met_knobs.eye.w );\n"
	"\t}\n"
	"\treturn hit;\n"
	"}\n"
	"\n"
	"float3 met_leaning ( float3 n, float3 v, float a, float2 chance ) {\n"
	"\tfloat3 across = facing_across ( n );\n"
	"\tfloat3 up = cross ( n, across );\n"
	"\tfloat3 seen = normalize ( float3 ( dot ( v, across ) * a, dot ( v, up ) * a, max ( dot ( v, n ), 0.0001 ) ) );\n"
	"\tfloat turn = chance.x * 6.2831853;\n"
	"\tfloat high = ( 1.0 - chance.y ) * ( 1.0 + seen.z ) - seen.z;\n"
	"\tfloat side = sqrt ( clamp ( 1.0 - high * high, 0.0, 1.0 ) );\n"
	"\tfloat3 half = float3 ( side * cos ( turn ), side * sin ( turn ), high ) + seen;\n"
	"\thalf = normalize ( float3 ( half.xy * a, max ( half.z, 0.000001 ) ) );\n"
	"\treturn across * half.x + up * half.y + n * half.z;\n"
	"}\n"
	"\n"
	"float3 met_spread ( float3 n, float2 chance ) {\n"
	"\tfloat high = chance.y * 2.0 - 1.0;\n"
	"\tfloat side = sqrt ( 1.0 - high * high );\n"
	"\treturn normalize ( n * 1.0001 + float3 ( side * cos ( chance.x * 6.2831853 ), side * sin ( chance.x * 6.2831853 ), high ) );\n"
	"}\n"
	"\n"
	"float3 met_sunward ( float2 chance ) {\n"
	"\tfloat3 sun = met_knobs.sun.xyz;\n"
	"\tfloat3 across = facing_across ( sun );\n"
	"\tfloat turn = chance.x * 6.2831853;\n"
	"\tfloat out = sqrt ( chance.y ) * met_knobs.sun.w;\n"
	"\treturn normalize ( sun + across * ( cos ( turn ) * out ) + cross ( sun, across ) * ( sin ( turn ) * out ) );\n"
	"}\n"
	"\n"
	"uint met_folded ( float3 way ) {\n"
	"\tfloat2 fold = way.xy / ( abs ( way.x ) + abs ( way.y ) + abs ( way.z ) );\n"
	"\tif ( way.z < 0.0 )\n"
	"\t\tfold = facing_turned ( fold );\n"
	"\tuint2 steps = uint2 ( round ( ( fold + 1.0 ) * 32767.0 ) );\n"
	"\treturn steps.x | ( steps.y << 16u );\n"
	"}\n"
	"\n"
	"compute ( 8, 8, 1 ) void met_trace ( uint3 thread : thread_id ) {\n"
	"\tfloat4 size = met_knobs.size;\n"
	"\tif ( float ( thread.x ) >= size.x || float ( thread.y ) >= size.y )\n"
	"\t\treturn;\n"
	"\tint2 at = int2 ( thread.xy );\n"
	"\tint2 full = min ( at * int ( met_knobs.row.x ), int2 ( met_knobs.row.yz ) - 1 );\n"
	"\tfloat depth = load ( met_deep, full, 0 ).r;\n"
	"\tfloat4 gloss = load ( met_gloss, full, 0 );\n"
	"\tbool matte = met_knobs.row.w > 0.5;\n"
	"\tif ( depth <= 0.0 || gloss.w < 0.5 || ( !matte && gloss.z > size.z ) ) {\n"
	"\t\tstore ( met_hits, at, uint4 ( 0u, 4294967294u, 0u, 0u ) );\n"
	"\t\tstore ( met_ways, at, uint4 ( 0u ) );\n"
	"\t\treturn;\n"
	"\t}\n"
	"\tfloat3 n = facing_flat ( gloss.xyz );\n"
	"\tfloat3 flat = facing_flat ( load ( met_facing, full, 0 ).xyz );\n"
	"\tfloat3 look = met_looked ( full, depth, flat, met_even ( thread.yx + 977u, uint ( met_knobs.view.w ) ) );\n"
	"\tfloat3 v = met_knobs.view.z > 0.5 ? cross ( met_knobs.right.xyz, met_knobs.up.xyz ) : -normalize ( look );\n"
	"\tfloat2 chance = met_chance ( thread.xy, uint ( met_knobs.view.w ) );\n"
	"\tbool shade = met_knobs.row.w > 1.5;\n"
	"\tfloat3 way = shade ? met_sunward ( chance ) : matte ? met_spread ( n, chance ) : reflect ( -v, met_leaning ( n, v, gloss.z * gloss.z, chance ) );\n"
	"\tfloat under = dot ( way, flat );\n"
	"\tif ( shade && under <= 0.0 ) {\n"
	"\t\tstore ( met_hits, at, uint4 ( 0u, 4294967294u, 0u, 0u ) );\n"
	"\t\tstore ( met_ways, at, uint4 ( 0u ) );\n"
	"\t\treturn;\n"
	"\t}\n"
	"\tif ( under < 0.0 )\n"
	"\t\tway -= flat * ( 2.0 * under );\n"
	"\tway = normalize ( way );\n"
	"\tfloat3 start = met_knobs.eye.xyz + look + flat * ( 0.0005 + length ( look ) * size.w );\n"
	"\tuint4 hit;\n"
	"\tif ( !matte && met_knobs.sun.x > 0.5 )\n"
	"\t\thit = met_whole ( start, way );\n"
	"\telse\n"
	"\t\thit = met_meet ( start, 0.0, way, met_knobs.eye.w );\n"
	"\tif ( hit.y == 4294967295u )\n"
	"\t\thit = uint4 ( as_uint ( start.x ), 4294967295u, as_uint ( start.y ), as_uint ( start.z ) );\n"
	"\tstore ( met_hits, at, hit );\n"
	"\tstore ( met_ways, at, uint4 ( met_folded ( way ), 0u, 0u, 0u ) );\n"
	"}\n";

constinit const char* const graphics::meeting_clear_source =
	"[pass] texture2d met_gloss;\n"
	"[pass] image2d < rgba32ui > met_hits;\n"
	"[pass] texture2d < uint > met_ended;\n"
	"[pass] texture2d < uint > met_ways;\n"
	"[pass] buffer < float4 > met_rows;\n"
	"[pass] buffer < uint2 > met_points;\n"
	"[pass] buffer < uint > met_indices;\n"
	"\n"
	"float3 met_corner ( uint k, uint at ) {\n"
	"\tfloat3 point = as_float ( uint3 ( met_points [ at * 7u ], met_points [ at * 7u + 1u ].x ) );\n"
	"\treturn met_rows [ k ].xyz * point.x + met_rows [ k + 1u ].xyz * point.y + met_rows [ k + 2u ].xyz * point.z;\n"
	"}\n"
	"\n"
	"bool met_unseen ( uint4 hit, float3 way, float3 place ) {\n"
	"\tuint k = uint ( met_knobs.sun.y ) + hit.y * 14u;\n"
	"\tuint4 kept = as_uint ( met_rows [ k + 11u ] );\n"
	"\tif ( ( kept.w & 2u ) != 0u )\n"
	"\t\treturn dot ( met_rows [ k + 8u ].xyz, place ) > met_rows [ k + 8u ].w;\n"
	"\tif ( ( kept.w & 1u ) == 0u )\n"
	"\t\treturn false;\n"
	"\tuint corner = kept.y + hit.z * 3u;\n"
	"\tfloat3 first = met_corner ( k, kept.x + met_indices [ corner ] );\n"
	"\tfloat3 turned = cross ( met_corner ( k, kept.x + met_indices [ corner + 1u ] ) - first, met_corner ( k, kept.x + met_indices [ corner + 2u ] ) - first );\n"
	"\treturn dot ( turned, way ) > 0.0;\n"
	"}\n"
	"\n"
	"compute ( 8, 8, 1 ) void met_clear ( uint3 thread : thread_id ) {\n"
	"\tfloat4 size = met_knobs.size;\n"
	"\tif ( float ( thread.x ) >= size.x || float ( thread.y ) >= size.y )\n"
	"\t\treturn;\n"
	"\tint2 at = int2 ( thread.xy );\n"
	"\tuint4 ended = load ( met_ended, at, 0 );\n"
	"\tuint4 hit = uint4 ( 0u, 4294967294u, 0u, 0u );\n"
	"\tif ( ended.y == 4294967294u ) {\n"
	"\t\tstore ( met_hits, at, hit );\n"
	"\t\treturn;\n"
	"\t}\n"
	"\tint2 full = min ( at * int ( met_knobs.row.x ), int2 ( met_knobs.row.yz ) - 1 );\n"
	"\tfloat3 flat = facing_flat ( load ( met_facing, full, 0 ).xyz );\n"
	"\tfloat3 look = met_looked ( full, load ( met_deep, full, 0 ).r, flat, met_even ( thread.yx + 977u, uint ( met_knobs.view.w ) ) );\n"
	"\tfloat3 start = met_knobs.eye.xyz + look + flat * ( 0.0005 + length ( look ) * size.w );\n"
	"\tuint kept = load ( met_ways, at, 0 ).x;\n"
	"\tfloat3 way = facing_flat ( float3 ( float2 ( float ( kept & 65535u ), float ( kept >> 16u ) ) / 32767.0 - 1.0, 0.0 ) );\n"
	"\tfloat far = ended.y == 4294967295u ? met_knobs.eye.w : as_float ( ended.x ) * 0.9999;\n"
	"\tfloat near = 0.0;\n"
	"\tuint left = uint ( met_knobs.sun.x ) + 1u;\n"
	"\tfor ( uint i = 0u; i < 24u && left > 0u && near < far; i++ ) {\n"
	"\t\tuint4 next = met_meet ( start, near, way, far );\n"
	"\t\tif ( next.y == 4294967295u )\n"
	"\t\t\tbreak;\n"
	"\t\tnear = as_float ( next.x ) * 1.00001 + 0.00005;\n"
	"\t\tif ( met_unseen ( next, way, start + way * as_float ( next.x ) ) )\n"
	"\t\t\tcontinue;\n"
	"\t\tleft--;\n"
	"\t\tif ( left == 0u )\n"
	"\t\t\thit = next;\n"
	"\t}\n"
	"\tstore ( met_hits, at, hit );\n"
	"}\n";

constinit const char* const graphics::meeting_marks_source =
	"[draw] uniform met_marking {\n"
	"\tfloat4 row;\n"
	"}\n"
	"\n"
	"[pass] buffer < float4 > met_rows;\n"
	"[pass] texture2d < uint > met_hits;\n"
	"\n"
	"struct met_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"}\n"
	"\n"
	"struct met_depth {\n"
	"\tfloat deep : depth;\n"
	"}\n"
	"\n"
	"vertex met_to_pixel met_marks_vertex ( uint corner : vertex_index ) {\n"
	"\tmet_to_pixel out;\n"
	"\tout.position = float4 ( float ( ( corner << 1u ) & 2u ) * 2.0 - 1.0, 1.0 - float ( corner & 2u ) * 2.0, 0, 1 );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel met_depth met_marks_pixel ( met_to_pixel from ) {\n"
	"\tuint item = load ( met_hits, int2 ( from.position.xy ), 0 ).y;\n"
	"\tuint look = item == 4294967295u ? 1u : 0u;\n"
	"\tif ( item < 4294967294u )\n"
	"\t\tlook = as_uint ( met_rows [ uint ( met_marking.row.x ) + item * 14u + 11u ].z ) + 2u;\n"
	"\tmet_depth out;\n"
	"\tout.deep = float ( look ) / 65536.0;\n"
	"\treturn out;\n"
	"}\n";

bool graphics::meeting_begin ( meeting_drawer& drawer, const mesh_drawer& meshes ) {

	shade::result code [ 8 ];
	stock::writer whole;
	stock::text trace = stock::writer ( ).add ( facings_source ).add ( walking_source ( meshes.walks ) ).add ( meeting_rays_source ).add ( meeting_trace_source ).take ( );
	stock::text clear = stock::writer ( ).add ( facings_source ).add ( walking_source ( meshes.walks ) ).add ( meeting_rays_source ).add ( meeting_clear_source ).take ( );

	stock::text met = stock::writer ( ).add ( walking_source ( meshes.walks ) ).add ( meeting_source ).take ( );

	meshes_source ( whole, met.get ( ) );
	drawer.on = meshes.on;

	bool fine = shaders_compile ( trace.get ( ), "met_trace", code [ 0 ], drawer.problem ) && shaders_compile ( meeting_marks_source, "met_marks_vertex", code [ 1 ], drawer.problem ) && shaders_compile ( meeting_marks_source, "met_marks_pixel", code [ 2 ], drawer.problem );

	fine = fine && shaders_compile ( whole.get ( ), "met_vertex", code [ 3 ], drawer.problem ) && shaders_compile ( whole.get ( ), "met_pixel", code [ 4 ], drawer.problem ) && shaders_compile ( whole.get ( ), "met_sky", code [ 5 ], drawer.problem ) && shaders_compile ( whole.get ( ), "met_lend", code [ 6 ], drawer.problem ) && shaders_compile ( clear.get ( ), "met_clear", code [ 7 ], drawer.problem );

	if ( !fine )
		return false;

	const shade::reflection* tracing [ 1 ] = { &code [ 0 ].reflect };
	const shade::reflection* clearing [ 1 ] = { &code [ 7 ].reflect };
	const shade::reflection* marking [ 2 ] = { &code [ 1 ].reflect, &code [ 2 ].reflect };
	const shade::reflection* shading [ 2 ] = { &code [ 3 ].reflect, &code [ 4 ].reflect };
	const char* trace_names [ MEETING_TRACE_ITEMS ] = { "met_scene", "met_deep", "met_facing", "met_gloss", "met_hits", "met_ways", "met_rows" };
	const char* clear_names [ MEETING_CLEAR_ITEMS ] = { "met_scene", "met_deep", "met_facing", "met_gloss", "met_ended", "met_hits", "met_ways", "met_rows", "met_points", "met_indices" };
	const char* marks_names [ 2 ] = { "met_rows", "met_hits" };
	const char* own_names [ MEETING_OWN ] = { "met_scene", "met_points", "met_indices", "met_hits", "met_ways", "met_lent", "met_lent_by" };

	drawer.trace = shaders_make ( drawer.on, code [ 0 ] );
	drawer.marks_vertex = shaders_make ( drawer.on, code [ 1 ] );
	drawer.marks_pixel = shaders_make ( drawer.on, code [ 2 ] );
	drawer.vertex = shaders_make ( drawer.on, code [ 3 ] );
	drawer.pixel = shaders_make ( drawer.on, code [ 4 ] );
	drawer.sky = shaders_make ( drawer.on, code [ 5 ] );
	drawer.lend = shaders_make ( drawer.on, code [ 6 ] );
	drawer.clear_trace = shaders_make ( drawer.on, code [ 7 ] );
	fine = shaders_layouts ( drawer.on, tracing, 1, drawer.trace_layouts ) && shaders_layouts ( drawer.on, clearing, 1, drawer.clear_layouts ) && shaders_layouts ( drawer.on, marking, 2, drawer.marks_layouts ) && shaders_layouts ( drawer.on, shading, 2, drawer.layouts );

	for ( int32_t i = 0; i < MEETING_TRACE_ITEMS; i++ )
		drawer.trace_bindings [ i ] = shaders_binding ( code [ 0 ].reflect, trace_names [ i ] );

	for ( int32_t i = 0; i < MEETING_CLEAR_ITEMS; i++ )
		drawer.clear_bindings [ i ] = shaders_binding ( code [ 7 ].reflect, clear_names [ i ] );

	for ( int32_t i = 0; i < 2; i++ )
		drawer.marks_bindings [ i ] = shaders_binding ( code [ 2 ].reflect, marks_names [ i ] );

	for ( int32_t i = 0; i < MEETING_OWN; i++ )
		drawer.own_bindings [ i ] = shaders_binding ( code [ 4 ].reflect, own_names [ i ] );

	gpu::pipeline_desc desc;

	desc.compute = drawer.trace;
	desc.layout_count = 2;
	desc.layouts [ 0 ] = drawer.trace_layouts [ 0 ];
	desc.layouts [ 1 ] = drawer.trace_layouts [ 1 ];
	desc.draw_data_size = sizeof ( meeting_knobs );
	desc.name = "mirrored rays";
	drawer.trace_pipeline = gpu::pipeline_make ( drawer.on, desc );
	desc.compute = drawer.clear_trace;
	desc.layouts [ 0 ] = drawer.clear_layouts [ 0 ];
	desc.layouts [ 1 ] = drawer.clear_layouts [ 1 ];
	desc.name = "clear things mirrored";
	drawer.clear_pipeline = gpu::pipeline_make ( drawer.on, desc );
	desc = gpu::pipeline_desc ( );
	desc.vertex = drawer.marks_vertex;
	desc.pixel = drawer.marks_pixel;
	desc.layout_count = 2;
	desc.layouts [ 0 ] = drawer.marks_layouts [ 0 ];
	desc.layouts [ 1 ] = drawer.marks_layouts [ 1 ];
	desc.draw_data_size = 16;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.depth = gpu::format::D32_FLOAT;
	desc.depth_test = true;
	desc.depth_write = true;
	desc.depth_compare = gpu::compare::ALWAYS;
	desc.name = "mirrored looks";
	drawer.marks_pipeline = gpu::pipeline_make ( drawer.on, desc );
	desc.vertex = drawer.vertex;
	desc.pixel = drawer.pixel;
	desc.layout_count = 3;

	desc.layouts [ 0 ] = drawer.layouts [ 0 ];
	desc.layouts [ 1 ] = drawer.layouts [ 1 ];
	desc.layouts [ 2 ] = meshes.layouts [ 2 ];

	desc.draw_data_size = MESH_DRAW_DATA;
	desc.colors [ 0 ] = gpu::format::RGBA16_FLOAT;
	desc.color_count = 1;
	desc.depth_write = false;
	desc.depth_compare = gpu::compare::EQUAL;
	desc.name = "mirrored surfaces";
	drawer.plain.desc = desc;
	drawer.plain.traced = true;
	drawer.over.desc = desc;
	drawer.over.desc.name = "mirrored clear surfaces";
	drawer.over.desc.blends [ 0 ].on = true;
	drawer.over.desc.blends [ 0 ].color_from = gpu::blend_factor::ONE;
	drawer.over.desc.blends [ 0 ].color_to = gpu::blend_factor::ONE_MINUS_SOURCE_ALPHA;
	drawer.over.desc.blends [ 0 ].alpha_from = gpu::blend_factor::ZERO;
	drawer.over.desc.blends [ 0 ].alpha_to = gpu::blend_factor::ONE;
	drawer.over.traced = true;
	desc.pixel = drawer.sky;
	desc.name = "mirrored sky";
	drawer.sky_pipeline.desc = desc;
	desc.pixel = drawer.lend;
	desc.colors [ 1 ] = gpu::format::RGBA16_FLOAT;
	desc.color_count = 2;
	desc.depth = gpu::pipeline_desc ( ).depth;
	desc.depth_test = false;
	desc.name = "light at mirrored places";
	drawer.lend_pipeline = gpu::pipeline_make ( drawer.on, desc );
	fine = fine && drawer.lend_pipeline.value && drawer.trace_pipeline.value && drawer.clear_pipeline.value && drawer.marks_pipeline.value && sampling_take ( drawer.on, drawer.plain, 1 ).value && sampling_take ( drawer.on, drawer.over, 1 ).value &&sampling_take ( drawer.on, drawer.sky_pipeline, 1 ).value;

	if ( !fine )
		drawer.problem = stock::text ( "the pipelines of traced mirrors could not be made" );

	return fine;

}

void graphics::meeting_end ( meeting_drawer& drawer ) {

	const gpu::shader shaders [ 8 ] = { drawer.trace, drawer.clear_trace, drawer.marks_vertex, drawer.marks_pixel, drawer.vertex, drawer.pixel, drawer.sky, drawer.lend };

	gpu::pipeline_destroy ( drawer.on, drawer.trace_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.clear_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.marks_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.lend_pipeline );
	sampling_drop ( drawer.on, drawer.plain );
	sampling_drop ( drawer.on, drawer.over );
	sampling_drop ( drawer.on, drawer.sky_pipeline );

	for ( gpu::shader one : shaders )
		gpu::shader_destroy ( drawer.on, one );

	for ( int32_t i = 0; i < 4; i++ ) {

		gpu::bind_layout_destroy ( drawer.on, drawer.trace_layouts [ i ] );
		gpu::bind_layout_destroy ( drawer.on, drawer.clear_layouts [ i ] );
		gpu::bind_layout_destroy ( drawer.on, drawer.marks_layouts [ i ] );
		gpu::bind_layout_destroy ( drawer.on, drawer.layouts [ i ] );

	}

	drawer = meeting_drawer ( );

}

bool graphics::meeting_make ( meeting_drawer& drawer, int32_t width, int32_t height, int32_t step, meeting_picture& out ) {

	gpu::texture_desc desc;

	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.width = ( width + step - 1 ) / step;
	desc.height = ( height + step - 1 ) / step;
	desc.name = "mirrored light";
	out.light = gpu::texture_make ( drawer.on, desc );
	desc.uses = GPU_TEXTURE_STORAGE | GPU_TEXTURE_SAMPLED;
	desc.pixels = gpu::format::RGBA32_UINT;
	desc.name = "mirrored places";
	out.hits = gpu::texture_make ( drawer.on, desc );
	desc.pixels = gpu::format::R32_UINT;
	desc.name = "mirrored ways";
	out.ways = gpu::texture_make ( drawer.on, desc );
	desc.uses = GPU_TEXTURE_DEPTH_TARGET;
	desc.pixels = gpu::format::D32_FLOAT;
	desc.name = "mirrored looks";
	out.marks = gpu::texture_make ( drawer.on, desc );
	out.width = desc.width;
	out.height = desc.height;
	out.step = step;

	if ( out.light.value && out.hits.value && out.ways.value && out.marks.value )
		return true;

	meeting_drop ( drawer, out );

	return false;

}

void graphics::meeting_drop ( meeting_drawer& drawer, meeting_picture& which ) {

	const gpu::texture all [ 5 ] = { which.light, which.hits, which.ways, which.marks, which.clear_hits };
	behind_drawer behind;

	behind.on = drawer.on;
	behind_drop ( behind, which.under );

	for ( gpu::texture one : all )
		gpu::texture_destroy ( drawer.on, one );

	which = meeting_picture ( );

}

bool graphics::meeting_gloss_make ( meeting_drawer& drawer, int32_t width, int32_t height, gpu::texture& into ) {

	gpu::texture_desc desc;

	if ( into.value )
		return true;

	desc.width = width;
	desc.height = height;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "surface gloss";
	into = gpu::texture_make ( drawer.on, desc );

	return into.value != 0;

}

bool graphics::meeting_gloss_begin ( gpu::commands list, meeting_drawer& drawer, const crease_picture& surfaces, gpu::texture into ) {

	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, into );
	pass.colors [ 0 ].load = gpu::load_choice::LOAD;
	pass.color_count = 1;
	pass.depth.target = gpu::texture_view ( drawer.on, surfaces.deep );
	pass.depth.load = gpu::load_choice::LOAD;
	pass.width = surfaces.width;
	pass.height = surfaces.height;
	pass.name = "gloss";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( surfaces.width ), static_cast < float > ( surfaces.height ) );
	gpu::scissor_set ( list, 0, 0, surfaces.width, surfaces.height );

	return true;

}

bool graphics::meeting_draw ( meeting_drawer& drawer, mesh_drawer& meshes, const around_state& around, gpu::commands list, const meeting_view& view, const meeting_picture& into ) {

	tools::mark_scope marked ( "mirrored rays", tools::mark_group::PASS );
	const mirror_view mirror = meshes.mirror;
	const crease_picture* nearby = meshes.nearby;
	float constants [ MESH_DRAW_DATA / 4 ];
	int64_t offset = 0;
	bool fine = meeting_lights ( meshes, around, view, offset, constants );
	meeting_rows rows = { meshes.lamp_memory.buffer, offset, meshes.lamp_size, meshes.extra_at / 16 };

	fine = fine && meeting_trace ( drawer, around, list, view, into, around.cut && !view.matte ? &rows : nullptr ) && meeting_marks ( drawer, meshes, list, offset, into.hits, into );

	if ( fine && view.relit )
		fine = meeting_lend ( drawer, meshes, around, list, offset, constants, into, *view.relit ) && relighting_draw ( *view.relighting, list, view, into, *view.relit );

	fine = fine && meeting_shade ( drawer, meshes, around, list, view, offset, constants, into );
	meshes.mirror = mirror;
	meshes.nearby = nearby;
	meshes.meeting = meeting_kind::NONE;

	return fine;

}

bool graphics::meeting_clear ( meeting_drawer& drawer, mesh_drawer& meshes, const around_state& around, const around_state& clear, behind_drawer& behind, gpu::commands list, const meeting_view& view, meeting_picture& into ) {

	if ( clear.items.empty ( ) )
		return true;

	tools::mark_scope marked ( "mirrored clear things", tools::mark_group::PASS );
	const mirror_view mirror = meshes.mirror;
	const crease_picture* nearby = meshes.nearby;
	float constants [ MESH_DRAW_DATA / 4 ];
	int64_t offset = 0;
	bool fine = meeting_clear_room ( drawer, behind, clear.glassy, into ) && meeting_lights ( meshes, clear, view, offset, constants );
	gpu::bind_set set = fine ? meeting_set ( drawer, meshes, around, &clear, offset, into, view.relit ) : gpu::bind_set ( );

	fine = fine && set.value;

	for ( int32_t i = MEETING_CLEAR_LAYERS - 1; fine && i >= 0; i-- ) {

		fine = meeting_clear_trace ( drawer, meshes, clear, list, view, offset, into, i ) && meeting_marks ( drawer, meshes, list, offset, into.clear_hits, into );
		fine = fine && ( !clear.glassy || behind_fill ( list, behind, into.under ) ) && meeting_clear_shade ( drawer, meshes, clear, list, set, constants, into );

	}

	gpu::bind_set_destroy ( drawer.on, set );
	meshes.mirror = mirror;
	meshes.nearby = nearby;
	meshes.meeting = meeting_kind::NONE;

	return fine;

}

bool graphics::meeting_clear_room ( meeting_drawer& drawer, behind_drawer& behind, bool glassy, meeting_picture& into ) {

	if ( !into.clear_hits.value ) {

		gpu::texture_desc desc = *gpu::texture_about ( drawer.on, into.hits );

		desc.name = "mirrored clear places";
		into.clear_hits = gpu::texture_make ( drawer.on, desc );

	}

	return into.clear_hits.value && ( !glassy || into.under.mips > 0 || behind_make ( behind, into.light, into.width, into.height, into.under ) );

}

bool graphics::meeting_clear_trace ( meeting_drawer& drawer, const mesh_drawer& meshes, const around_state& clear, gpu::commands list, const meeting_view& view, int64_t offset, const meeting_picture& into, int32_t layer ) {

	const gpu::texture pictures [ 6 ] = { view.surfaces->deep, view.surfaces->facing, view.gloss, into.hits, into.clear_hits, into.ways };
	gpu::bind_item items [ MEETING_CLEAR_ITEMS ];
	meeting_knobs knobs;

	meeting_knobs_fill ( view, into, knobs );
	knobs.sun [ 0 ] = static_cast < float > ( layer );
	knobs.sun [ 1 ] = static_cast < float > ( meshes.extra_at / 16 );

	for ( int32_t i = 0; i < MEETING_CLEAR_ITEMS; i++ )
		items [ i ].slot = drawer.clear_bindings [ i ];

	for ( int32_t i = 0; i < 6; i++ )
		items [ i + 1 ].picture = gpu::texture_view ( drawer.on, pictures [ i ] );

	walking_bind ( clear.walk, clear.scene, items [ 0 ] );
	items [ 7 ].data = meshes.lamp_memory.buffer;
	items [ 7 ].offset = offset;
	items [ 7 ].size = meshes.lamp_size;
	items [ 8 ].data = clear.pool.points.data;
	items [ 9 ].data = clear.pool.indices.data;

	gpu::bind_set set = gpu::bind_set_make ( drawer.on, drawer.clear_layouts [ 1 ], items, MEETING_CLEAR_ITEMS );
	bool fine = set.value && gpu::pipeline_set ( list, drawer.clear_pipeline ) && gpu::draw_data ( list, &knobs, sizeof ( knobs ) ) && gpu::bind_set_use ( list, 1, set ) && gpu::dispatch ( list, ( into.width + 7 ) / 8, ( into.height + 7 ) / 8, 1 );

	gpu::bind_set_destroy ( drawer.on, set );

	return fine;

}

bool graphics::meeting_clear_shade ( meeting_drawer& drawer, mesh_drawer& meshes, const around_state& clear, gpu::commands list, gpu::bind_set set, const float* constants, const meeting_picture& into ) {

	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, into.light );
	pass.colors [ 0 ].load = gpu::load_choice::LOAD;
	pass.color_count = 1;
	pass.depth.target = gpu::texture_view ( drawer.on, into.marks );
	pass.depth.load = gpu::load_choice::LOAD;
	pass.width = into.width;
	pass.height = into.height;
	pass.name = "mirrored clear things";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( into.width ), static_cast < float > ( into.height ) );
	gpu::scissor_set ( list, 0, 0, into.width, into.height );

	bool fine = gpu::pipeline_set ( list, sampling_take ( drawer.on, drawer.over, 1 ) ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && meeting_looks ( drawer, meshes, clear, list, set, drawer.over );

	gpu::pass_end ( list );

	return fine;

}

bool graphics::meeting_looks ( meeting_drawer& drawer, mesh_drawer& meshes, const around_state& around, gpu::commands list, gpu::bind_set set, sampled_pipeline& plain ) {

	gpu::bind_set usual = meshes_plain_set ( meshes, false );
	bool fine = usual.value != 0;

	for ( int32_t i = 0; fine && i < around.looks.count ( ); i++ ) {

		const around_look& look = around.looks [ i ];
		bool pours = look.pours && liquids_look ( meshes, look.paint ).met.value;
		bool worn = pours || look.paint < 0 || meshes.paints [ look.paint ].met.value;
		gpu::bind_layout layout = look.paint < 0 ? meshes.layouts [ 2 ] : meshes.paints [ look.paint ].layout;

		fine = gpu::pipeline_set ( list, pours ? sampling_take ( drawer.on, liquids_pipeline ( liquids_look ( meshes, look.paint ), layout, plain, liquid_faces::ALL ), 1 ) : meeting_take ( drawer, meshes, look.paint, plain ) ) && gpu::bind_set_use ( list, 1, set ) && gpu::bind_set_use ( list, 2, worn ? look.set : usual ) && gpu::draw ( list, 3, 1, 0, i + 2 );

	}

	return fine;

}

bool graphics::meeting_lights ( mesh_drawer& meshes, const around_state& around, const meeting_view& view, int64_t& offset, float* constants ) {

	meshes_constants ( view.view_projection, view.eye, *view.light, constants );
	meshes.mirror = mirror_view ( );
	meshes.mirror.settings.strength = 0.0f;
	meshes.mirror.before = view.before;
	meshes.nearby = view.surfaces;
	meshes.meeting = around.clear ? meeting_kind::CLEAR : view.matte ? ( view.before ? meeting_kind::MATTE_AGAIN : meeting_kind::MATTE ) : meeting_kind::MIRROR;
	meshes.met_turn = static_cast < int32_t > ( view.turn % 4096 );
	meshes.met_spill = view.matte || view.shade ? 0.0f : view.before ? view.spill : -view.spill;
	meshes.extra_bytes = static_cast < int64_t > ( around.rows.count ( ) ) * AROUND_ROW_BYTES;

	bool fine = meshes_lamps_write ( meshes, view.view_projection, view.eye, *view.light, offset, constants [ 31 ] );

	if ( fine )
		stock::bytes_copy ( meshes.extra, around.rows.data ( ), meshes.extra_bytes );

	meshes.extra_bytes = 0;

	return fine;

}

void graphics::meeting_knobs_fill ( const meeting_view& view, const meeting_picture& into, meeting_knobs& knobs ) {

	crease_lens lens;

	creases_lens ( view.view_projection, view.eye, lens );
	stock::bytes_copy ( knobs.right, lens.right, 16 );
	stock::bytes_copy ( knobs.up, lens.up, 16 );
	stock::bytes_copy ( knobs.deep_by, lens.deep_by, 16 );
	knobs.view [ 0 ] = lens.middle [ 0 ];
	knobs.view [ 1 ] = lens.middle [ 1 ];
	knobs.view [ 2 ] = lens.ahead [ 3 ];
	knobs.view [ 3 ] = static_cast < float > ( view.turn % 4096 );
	stock::bytes_copy ( knobs.eye, view.eye, 12 );
	knobs.eye [ 3 ] = view.reach * 2.0f;
	knobs.size [ 0 ] = static_cast < float > ( into.width );
	knobs.size [ 1 ] = static_cast < float > ( into.height );
	knobs.size [ 2 ] = view.rough;
	knobs.size [ 3 ] = MEETING_LIFT;
	knobs.row [ 0 ] = static_cast < float > ( into.step );
	knobs.row [ 1 ] = static_cast < float > ( view.surfaces->width );
	knobs.row [ 2 ] = static_cast < float > ( view.surfaces->height );
	knobs.row [ 3 ] = view.shade ? 2.0f : view.matte ? 1.0f : 0.0f;

	stock::vector3 sun = stock::normalize ( stock::vector3 { -view.light->sun [ 0 ], -view.light->sun [ 1 ], -view.light->sun [ 2 ] } );

	stock::bytes_copy ( knobs.sun, &sun, 12 );
	knobs.sun [ 3 ] = view.light->sun_wide;

}

bool graphics::meeting_trace ( meeting_drawer& drawer, const around_state& around, gpu::commands list, const meeting_view& view, const meeting_picture& into, const meeting_rows* rows ) {

	const gpu::texture pictures [ 5 ] = { view.surfaces->deep, view.surfaces->facing, view.gloss, into.hits, into.ways };
	gpu::bind_item items [ MEETING_TRACE_ITEMS ];
	meeting_knobs knobs;

	meeting_knobs_fill ( view, into, knobs );

	if ( !view.shade && !view.matte ) {

		knobs.sun [ 0 ] = rows ? 1.0f : 0.0f;
		knobs.sun [ 1 ] = rows ? static_cast < float > ( rows->first ) : 0.0f;

	}

	items [ 6 ].slot = drawer.trace_bindings [ 6 ];
	items [ 6 ].data = rows ? rows->data : around.pool.points.data;
	items [ 6 ].offset = rows ? rows->offset : 0;
	items [ 6 ].size = rows ? rows->size : 0;
	items [ 0 ].slot = drawer.trace_bindings [ 0 ];
	walking_bind ( around.walk, around.scene, items [ 0 ] );

	for ( int32_t i = 0; i < 5; i++ ) {

		items [ i + 1 ].slot = drawer.trace_bindings [ i + 1 ];
		items [ i + 1 ].picture = gpu::texture_view ( drawer.on, pictures [ i ] );

	}

	gpu::bind_set set = gpu::bind_set_make ( drawer.on, drawer.trace_layouts [ 1 ], items, MEETING_TRACE_ITEMS );
	bool fine = set.value && gpu::pipeline_set ( list, drawer.trace_pipeline ) && gpu::draw_data ( list, &knobs, sizeof ( knobs ) ) && gpu::bind_set_use ( list, 1, set ) && gpu::dispatch ( list, ( into.width + 7 ) / 8, ( into.height + 7 ) / 8, 1 );

	gpu::bind_set_destroy ( drawer.on, set );

	return fine;

}

bool graphics::meeting_marks ( meeting_drawer& drawer, const mesh_drawer& meshes, gpu::commands list, int64_t offset, gpu::texture hits, const meeting_picture& into ) {

	const float row [ 4 ] = { static_cast < float > ( meshes.extra_at / 16 ) };
	gpu::bind_item items [ 2 ];
	gpu::pass_desc pass;

	items [ 0 ].slot = drawer.marks_bindings [ 0 ];
	items [ 0 ].data = meshes.lamp_memory.buffer;
	items [ 0 ].offset = offset;
	items [ 0 ].size = meshes.lamp_size;
	items [ 1 ].slot = drawer.marks_bindings [ 1 ];
	items [ 1 ].picture = gpu::texture_view ( drawer.on, hits );
	pass.depth.target = gpu::texture_view ( drawer.on, into.marks );
	pass.depth.load = gpu::load_choice::DISCARD;
	pass.width = into.width;
	pass.height = into.height;
	pass.name = "mirrored looks";

	gpu::bind_set set = gpu::bind_set_make ( drawer.on, drawer.marks_layouts [ 1 ], items, 2 );
	bool fine = set.value && gpu::pass_begin ( list, pass );

	if ( fine ) {

		gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( into.width ), static_cast < float > ( into.height ) );
		gpu::scissor_set ( list, 0, 0, into.width, into.height );
		fine = gpu::pipeline_set ( list, drawer.marks_pipeline ) && gpu::draw_data ( list, row, sizeof ( row ) ) && gpu::bind_set_use ( list, 1, set ) && gpu::draw ( list, 3 );
		gpu::pass_end ( list );

	}

	gpu::bind_set_destroy ( drawer.on, set );

	return fine;

}

bool graphics::meeting_lend ( meeting_drawer& drawer, mesh_drawer& meshes, const around_state& around, gpu::commands list, int64_t offset, const float* constants, const meeting_picture& from, const relighting_picture& into ) {

	gpu::bind_set set = meeting_set ( drawer, meshes, around, nullptr, offset, from, nullptr );
	gpu::bind_set plain = meshes_plain_set ( meshes, false );
	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, into.fresh );
	pass.colors [ 0 ].load = gpu::load_choice::DISCARD;
	pass.colors [ 1 ].target = gpu::texture_view ( drawer.on, into.fresh_by );
	pass.colors [ 1 ].load = gpu::load_choice::DISCARD;
	pass.color_count = 2;
	pass.width = into.width;
	pass.height = into.height;
	pass.name = "light at mirrored places";

	bool fine = set.value && plain.value && gpu::pass_begin ( list, pass );

	if ( fine ) {

		gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( into.width ), static_cast < float > ( into.height ) );
		gpu::scissor_set ( list, 0, 0, into.width, into.height );
		fine = gpu::pipeline_set ( list, drawer.lend_pipeline ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 1, set ) && gpu::bind_set_use ( list, 2, plain ) && gpu::draw ( list, 3 );
		gpu::pass_end ( list );

	}

	gpu::bind_set_destroy ( drawer.on, set );

	return fine;

}

bool graphics::meeting_shade ( meeting_drawer& drawer, mesh_drawer& meshes, const around_state& around, gpu::commands list, const meeting_view& view, int64_t offset, const float* constants, const meeting_picture& into ) {

	gpu::bind_set set = meeting_set ( drawer, meshes, around, nullptr, offset, into, view.relit );
	gpu::bind_set plain = meshes_plain_set ( meshes, false );
	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, into.light );
	pass.color_count = 1;
	pass.depth.target = gpu::texture_view ( drawer.on, into.marks );
	pass.depth.load = gpu::load_choice::LOAD;
	pass.width = into.width;
	pass.height = into.height;
	pass.name = "mirrored light";

	bool fine = set.value && plain.value && gpu::pass_begin ( list, pass );

	if ( fine ) {

		gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( into.width ), static_cast < float > ( into.height ) );
		gpu::scissor_set ( list, 0, 0, into.width, into.height );
		fine = gpu::pipeline_set ( list, sampling_take ( drawer.on, drawer.sky_pipeline, 1 ) ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 1, set ) && gpu::bind_set_use ( list, 2, plain ) && gpu::draw ( list, 3, 1, 0, 1 ) && meeting_looks ( drawer, meshes, around, list, set, drawer.plain );
		gpu::pass_end ( list );

	}

	gpu::bind_set_destroy ( drawer.on, set );

	return fine;

}

gpu::pipeline graphics::meeting_take ( meeting_drawer& drawer, mesh_drawer& meshes, int32_t paint, sampled_pipeline& plain ) {

	if ( paint < 0 || !meshes.paints [ paint ].met.value )
		return sampling_take ( drawer.on, plain, 1 );

	return sampling_take ( drawer.on, paints_pipeline ( meshes.paints [ paint ], plain ), 1 );

}

gpu::bind_set graphics::meeting_set ( const meeting_drawer& drawer, mesh_drawer& meshes, const around_state& around, const around_state* clear, int64_t offset, const meeting_picture& of, const relighting_picture* relit ) {

	gpu::bind_item items [ MESH_PASS_ITEMS + MEETING_OWN ];
	gpu::bind_item* own = items + MESH_PASS_ITEMS;
	const pool_state& pool = clear ? clear->pool : around.pool;

	meshes_pass_items ( meshes, offset, clear ? of.under.picture : gpu::texture ( ), items );

	for ( int32_t i = 0; i < MEETING_OWN; i++ )
		own [ i ].slot = drawer.own_bindings [ i ];

	walking_bind ( around.walk, around.scene, own [ 0 ] );
	own [ 1 ].data = pool.points.data;
	own [ 2 ].data = pool.indices.data;
	own [ 3 ].picture = gpu::texture_view ( drawer.on, clear ? of.clear_hits : of.hits );
	own [ 4 ].picture = gpu::texture_view ( drawer.on, of.ways );
	own [ 5 ].picture = gpu::texture_view ( drawer.on, relit ? relit->smooth : meshes.white );
	own [ 6 ].picture = gpu::texture_view ( drawer.on, relit ? relit->by [ relit->now ] : meshes.white );

	return gpu::bind_set_make ( drawer.on, drawer.layouts [ 1 ], items, MESH_PASS_ITEMS + MEETING_OWN );

}