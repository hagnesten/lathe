#include "graphics/clouds/clouds.h"
#include "graphics/canvas/canvas.h"
#include "graphics/meshes/meshes.h"
#include "graphics/puffs/puffs.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::clouds_source =
	"[draw] texture3d cloud_puffs;\n"
	"[draw] sampler cloud_filter;\n"
	"\n"
	"struct cloud_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"}\n"
	"\n"
	"struct cloud_from_pixel {\n"
	"\tfloat4 behind : target0;\n"
	"\tfloat4 before : target1;\n"
	"}\n"
	"\n"
	"vertex cloud_to_pixel cloud_vertex ( uint corner : vertex_index ) {\n"
	"\tcloud_to_pixel out;\n"
	"\tout.position = float4 ( float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) ) * 2.0 - 1.0, 0, 1 );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float3 cloud_ray ( float2 spot ) {\n"
	"\tfloat4x4 lens = mesh_camera.view_projection;\n"
	"\tfloat3 ahead = float3 ( lens [ 0 ].w, lens [ 1 ].w, lens [ 2 ].w );\n"
	"\tfloat3 aside = float3 ( lens [ 0 ].x, lens [ 1 ].x, lens [ 2 ].x ) - ahead * spot.x;\n"
	"\tfloat3 above = float3 ( lens [ 0 ].y, lens [ 1 ].y, lens [ 2 ].y ) - ahead * spot.y;\n"
	"\tfloat3 ray = normalize ( cross ( aside, above ) );\n"
	"\treturn dot ( ray, ahead ) < 0.0 ? -ray : ray;\n"
	"}\n"
	"\n"
	"float2 cloud_crossed ( float climb, float curve, float rise ) {\n"
	"\tfloat inner = climb * climb + 4.0 * curve * rise;\n"
	"\tif ( inner < 0.0 )\n"
	"\t\treturn float2 ( 1000000000.0, -1000000000.0 );\n"
	"\tfloat root = climb < 0.0 ? sqrt ( inner ) - climb : -sqrt ( inner ) - climb;\n"
	"\tfloat one = root / ( 2.0 * curve );\n"
	"\tfloat other = root == 0.0 ? 0.0 : -2.0 * rise / root;\n"
	"\treturn float2 ( min ( one, other ), max ( one, other ) );\n"
	"}\n"
	"\n"
	"float2 cloud_span ( float climb, float curve, float up, float thick, float sea, float reach ) {\n"
	"\tif ( climb < 0.0 && up - climb * climb / ( 4.0 * curve ) < sea )\n"
	"\t\treach = min ( reach, up > sea ? cloud_crossed ( climb, curve, sea - up ).x : 0.0 );\n"
	"\tfloat2 low = cloud_crossed ( climb, curve, -up );\n"
	"\tfloat2 high = cloud_crossed ( climb, curve, thick - up );\n"
	"\tfloat enter = up < 0.0 ? low.y : max ( high.x, 0.0 );\n"
	"\tfloat leave = up >= 0.0 && low.x > enter ? min ( low.x, high.y ) : high.y;\n"
	"\treturn float2 ( enter, min ( leave, reach ) );\n"
	"}\n"
	"\n"
	"float cloud_thick ( float3 world, float up, bool fine ) {\n"
	"\tuint k = uint ( mesh_camera.ambient.w );\n"
	"\tfloat4 layer = mesh_lamps [ k ];\n"
	"\tfloat4 knobs = mesh_lamps [ k + 1u ];\n"
	"\tfloat share = up / layer.y;\n"
	"\tif ( share <= 0.0 || share >= 1.0 )\n"
	"\t\treturn 0.0;\n"
	"\tfloat3 at = float3 ( world.x, up, world.z ) * layer.z + float3 ( knobs.x, 0.0, knobs.y );\n"
	"\tfloat cover = knobs.z;\n"
	"\tif ( knobs.w > 0.0 )\n"
	"\t\tcover += ( sample_level ( cloud_puffs, cloud_filter, float3 ( at.x * 0.125, 0.37, at.z * 0.125 ), 0 ).b - 0.5 ) * knobs.w * 4.0 * knobs.z * ( 1.0 - knobs.z );\n"
	"\tfloat top = saturate ( share * 1.25 - 0.25 );\n"
	"\tfloat deep = sample_level ( cloud_puffs, cloud_filter, at, 0 ).r - 1.0 + cover * smoothstep ( 0.0, 0.1, share ) * ( 1.0 - top * top );\n"
	"\tif ( deep <= 0.0 )\n"
	"\t\treturn 0.0;\n"
	"\tfloat ragged = mesh_lamps [ k + 3u ].x * 0.25;\n"
	"\tdeep -= ragged * ( fine && ragged > 0.0 ? 1.0 - sample_level ( cloud_puffs, cloud_filter, at * 5.0, 0 ).g : 0.5 );\n"
	"\treturn saturate ( deep * 5.0 ) * mesh_lamps [ k + 2u ].w;\n"
	"}\n"
	"\n"
	"float cloud_leaning ( float forward, float along ) {\n"
	"\tfloat left = 1.0 + forward * forward - 2.0 * forward * along;\n"
	"\treturn ( 1.0 - forward * forward ) * 0.25 / ( left * sqrt ( left ) );\n"
	"}\n"
	"\n"
	"float cloud_sunlit ( float3 world, float up, float3 toward, float along ) {\n"
	"\tfloat thick = mesh_lamps [ uint ( mesh_camera.ambient.w ) ].y;\n"
	"\tfloat wide = thick * 0.02;\n"
	"\tfloat gone = 0.0;\n"
	"\tfloat away = 0.0;\n"
	"\tfor ( int i = 0; i < 6; i++ ) {\n"
	"\t\tfloat there = away + wide * 0.5;\n"
	"\t\tgone += cloud_thick ( world + toward * there, up + toward.y * there, false ) * wide;\n"
	"\t\taway += wide;\n"
	"\t\twide *= 1.8;\n"
	"\t}\n"
	"\tfloat sum = 0.0;\n"
	"\tfloat share = 1.0;\n"
	"\tfor ( int i = 0; i < 4; i++ ) {\n"
	"\t\tsum += ( cloud_leaning ( 0.8 * share, along ) * 0.7 + cloud_leaning ( -0.2 * share, along ) * 0.3 ) * exp ( -gone * share );\n"
	"\t\tshare *= 0.4;\n"
	"\t}\n"
	"\treturn sum;\n"
	"}\n"
	"\n"
	"float4 cloud_done ( float3 sum, float left, float seen, float3 ray ) {\n"
	"\tfloat hidden = 1.0 - left;\n"
	"\tif ( hidden <= 0.0001 )\n"
	"\t\treturn float4 ( 0, 0, 0, 1 );\n"
	"\tfloat away = seen / hidden;\n"
	"\tfloat reach = mesh_lamps [ uint ( mesh_camera.ambient.w ) ].w;\n"
	"\tfloat shown = 1.0 - smoothstep ( 0.4, 1.0, away / reach );\n"
	"\tfloat4 knobs = mesh_lamps [ 45u ];\n"
	"\tif ( knobs.x > 0.0 ) {\n"
	"\t\tfloat4 tint = mesh_lamps [ 46u ];\n"
	"\t\tfloat fogged = fog_share ( ray.y, away, mesh_camera.eye.y, knobs, tint.w );\n"
	"\t\tsum = lerp ( sum, fog_color ( ray, normalize ( -mesh_camera.sun.xyz ), tint.rgb, mesh_lamps [ 47u ] ) * hidden, fogged );\n"
	"\t}\n"
	"\treturn float4 ( sum * shown, 1.0 - hidden * shown );\n"
	"}\n"
	"\n"
	"float4 cloud_looked ( float3 ray, float start, float wall, out float4 before ) {\n"
	"\tuint k = uint ( mesh_camera.ambient.w );\n"
	"\tfloat4 layer = mesh_lamps [ k ];\n"
	"\tfloat4 setup = mesh_lamps [ k + 3u ];\n"
	"\tfloat3 tint = mesh_lamps [ k + 2u ].rgb;\n"
	"\tbefore = float4 ( 0, 0, 0, 1 );\n"
	"\tfloat up = mesh_camera.eye.y - layer.x;\n"
	"\tfloat curve = max ( ( 1.0 - ray.y * ray.y ) * 0.0000000786163522, 0.000000000001 );\n"
	"\tfloat2 span = cloud_span ( ray.y, curve, up, layer.y, mesh_lamps [ k + 4u ].x - layer.x, layer.w );\n"
	"\tif ( span.x >= span.y )\n"
	"\t\treturn float4 ( 0, 0, 0, 1 );\n"
	"\tspan.y = min ( span.y, span.x + layer.y * 20.0 );\n"
	"\tfloat wide = ( span.y - span.x ) / setup.y;\n"
	"\tfloat3 toward = normalize ( -mesh_camera.sun.xyz );\n"
	"\tfloat along = dot ( toward, ray );\n"
	"\tbool sunny = dot ( mesh_camera.sun_color.rgb, float3 ( 1.0 ) ) > 0.0;\n"
	"\tfloat3 over = mesh_sky_lit ( float3 ( 0, 1, 0 ) );\n"
	"\tfloat3 under = mesh_sky_lit ( float3 ( 0, -1, 0 ) );\n"
	"\tfloat3 sum = float3 ( 0.0 );\n"
	"\tfloat left = 1.0;\n"
	"\tfloat far = 0.0;\n"
	"\tbool met = wall <= span.x;\n"
	"\tfor ( int i = 0; i < int ( setup.y ); i++ ) {\n"
	"\t\tfloat near = span.x + wide * float ( i );\n"
	"\t\tfloat away = near + wide * start;\n"
	"\t\tfloat3 world = mesh_camera.eye.xyz + ray * away;\n"
	"\t\tfloat high = up + away * ( ray.y + away * curve );\n"
	"\t\tfloat thick = cloud_thick ( world, high, true );\n"
	"\t\tfloat3 given = float3 ( 0.0 );\n"
	"\t\tif ( thick > 0.0 ) {\n"
	"\t\t\tgiven = lerp ( under, over, saturate ( 0.3 + 0.7 * high / layer.y ) );\n"
	"\t\t\tif ( sunny )\n"
	"\t\t\t\tgiven += mesh_camera.sun_color.rgb * cloud_sunlit ( world, high, toward, along );\n"
	"\t\t\tgiven *= tint;\n"
	"\t\t}\n"
	"\t\tif ( !met && wall < near + wide ) {\n"
	"\t\t\tfloat kept = left * exp ( -thick * ( wall - near ) );\n"
	"\t\t\tbefore = cloud_done ( sum + given * ( left - kept ), kept, far + ( left - kept ) * away, ray );\n"
	"\t\t\tmet = true;\n"
	"\t\t}\n"
	"\t\tif ( thick > 0.0 ) {\n"
	"\t\t\tfloat kept = left * exp ( -thick * wide );\n"
	"\t\t\tsum += given * ( left - kept );\n"
	"\t\t\tfar += ( left - kept ) * away;\n"
	"\t\t\tleft = kept;\n"
	"\t\t\tif ( left < 0.005 )\n"
	"\t\t\t\tbreak;\n"
	"\t\t}\n"
	"\t}\n"
	"\tfloat4 behind = cloud_done ( sum, left, far, ray );\n"
	"\tif ( !met )\n"
	"\t\tbefore = behind;\n"
	"\treturn behind;\n"
	"}\n"
	"\n"
	"pixel cloud_from_pixel cloud_march ( cloud_to_pixel from ) {\n"
	"\tuint k = uint ( mesh_camera.ambient.w );\n"
	"\tfloat4 setup = mesh_lamps [ k + 3u ];\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tint2 seen = min ( at * 2, int2 ( setup.zw ) - 1 );\n"
	"\tfloat3 ray = cloud_ray ( ( float2 ( seen ) + 0.5 ) / setup.zw * float2 ( 2.0, -2.0 ) + float2 ( -1.0, 1.0 ) );\n"
	"\tfloat wall = 0.0;\n"
	"\tif ( mesh_lamps [ k + 4u ].y > 0.5 ) {\n"
	"\t\tfloat depth = load ( mesh_deep, seen, 0 ).r;\n"
	"\t\tfloat3 ahead = normalize ( float3 ( mesh_camera.view_projection [ 0 ].w, mesh_camera.view_projection [ 1 ].w, mesh_camera.view_projection [ 2 ].w ) );\n"
	"\t\tif ( depth > 0.0 )\n"
	"\t\t\twall = mesh_deep_away ( depth ) / max ( dot ( ray, ahead ), 0.0001 );\n"
	"\t}\n"
	"\tuint dice = ( ( uint ( at.x ) % 3u * 3u + uint ( at.y ) % 3u ) * 4u ) % 9u;\n"
	"\tfloat4 before;\n"
	"\tcloud_from_pixel out;\n"
	"\tout.behind = cloud_looked ( ray, ( float ( dice ) + 0.5 ) / 9.0, wall, before );\n"
	"\tout.before = before;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 cloud_round ( cloud_to_pixel from ) {\n"
	"\tfloat2 at = from.position.xy / mesh_lamps [ uint ( mesh_camera.ambient.w ) + 3u ].zw;\n"
	"\tfloat around = ( at.x - 0.5 ) * 6.2831853;\n"
	"\tfloat down = at.y * 3.14159265;\n"
	"\tfloat3 ray = float3 ( sin ( down ) * sin ( around ), cos ( down ), -sin ( down ) * cos ( around ) );\n"
	"\tfloat4 before;\n"
	"\tfloat4 seen = cloud_looked ( ray, 0.5, 0.0, before );\n"
	"\treturn float4 ( mesh_sky_seen ( ray, 0.02 ) * seen.a + seen.rgb, 1 );\n"
	"}\n"
	"\n"
	"pixel float4 cloud_shade ( cloud_to_pixel from ) {\n"
	"\tuint k = uint ( mesh_camera.ambient.w );\n"
	"\tfloat4 layer = mesh_lamps [ k ];\n"
	"\tfloat4 map = mesh_lamps [ k + 5u ];\n"
	"\tfloat3 toward = normalize ( -mesh_camera.sun.xyz );\n"
	"\tfloat2 at = ( from.position.xy * map.w - 0.5 ) * map.z + map.xy;\n"
	"\tfloat wide = layer.y / toward.y / 12.0;\n"
	"\tfloat gone = 0.0;\n"
	"\tfor ( int i = 0; i < 12; i++ ) {\n"
	"\t\tfloat away = wide * ( float ( i ) + 0.5 );\n"
	"\t\tfloat3 off = toward * away;\n"
	"\t\tgone += cloud_thick ( float3 ( at.x, 0.0, at.y ) + off, off.y, false ) * wide;\n"
	"\t}\n"
	"\treturn float4 ( exp ( -gone ), 0, 0, 1 );\n"
	"}\n";

constinit const char* const graphics::clouds_lay_source =
	"[pass] texture2d cloud_seen;\n"
	"\n"
	"[draw] uniform cloud_place {\n"
	"\tfloat4 size;\n"
	"}\n"
	"\n"
	"struct cloud_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"}\n"
	"\n"
	"vertex cloud_to_pixel cloud_sky_vertex ( uint corner : vertex_index ) {\n"
	"\tcloud_to_pixel out;\n"
	"\tout.position = float4 ( float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) ) * 2.0 - 1.0, 0, 1 );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 cloud_sky ( cloud_to_pixel from ) {\n"
	"\tfloat2 place = floor ( from.position.xy ) * 0.5;\n"
	"\tfloat2 part = place - floor ( place );\n"
	"\tint2 last = int2 ( cloud_place.size.xy ) - 1;\n"
	"\tfloat4 sum = float4 ( 0.0 );\n"
	"\tfor ( int y = -1; y <= 2; y++ ) {\n"
	"\t\tfor ( int x = -1; x <= 2; x++ ) {\n"
	"\t\t\tfloat across = x < 0 ? 1.0 - part.x : ( x > 1 ? part.x : 1.0 );\n"
	"\t\t\tfloat down = y < 0 ? 1.0 - part.y : ( y > 1 ? part.y : 1.0 );\n"
	"\t\t\tsum += load ( cloud_seen, clamp ( int2 ( floor ( place ) ) + int2 ( x, y ), int2 ( 0, 0 ), last ), 0 ) * ( across * down );\n"
	"\t\t}\n"
	"\t}\n"
	"\treturn sum / 9.0;\n"
	"}\n";

bool graphics::clouds_begin ( cloud_drawer& drawer, const mesh_drawer& meshes ) {

	stock::writer source;
	shade::result vertex_code;
	shade::result march_code;
	shade::result shade_code;
	shade::result round_code;
	shade::result lay_vertex_code;
	shade::result lay_code;

	drawer = cloud_drawer ( );
	drawer.on = meshes.on;
	meshes_source ( source );
	source.add ( clouds_source );

	if ( !shaders_compile ( source.get ( ), "cloud_vertex", vertex_code, drawer.problem ) || !shaders_compile ( source.get ( ), "cloud_march", march_code, drawer.problem ) || !shaders_compile ( source.get ( ), "cloud_shade", shade_code, drawer.problem ) || !shaders_compile ( source.get ( ), "cloud_round", round_code, drawer.problem ) || !shaders_compile ( clouds_lay_source, "cloud_sky_vertex", lay_vertex_code, drawer.problem ) || !shaders_compile ( clouds_lay_source, "cloud_sky", lay_code, drawer.problem ) )
		return false;

	const shade::reflection* march_stages [ 1 ] = { &march_code.reflect };
	const shade::reflection* lay_stages [ 1 ] = { &lay_code.reflect };
	gpu::texture_desc puffs;
	gpu::texture_desc shade;
	gpu::sampler_desc filter;
	gpu::bind_item items [ 2 ];
	gpu::pipeline_desc desc;

	drawer.vertex = shaders_make ( drawer.on, vertex_code );
	drawer.march = shaders_make ( drawer.on, march_code );
	drawer.shade = shaders_make ( drawer.on, shade_code );
	drawer.round = shaders_make ( drawer.on, round_code );
	drawer.lay_vertex = shaders_make ( drawer.on, lay_vertex_code );
	drawer.lay = shaders_make ( drawer.on, lay_code );
	puffs.kind = gpu::texture_kind::VOLUME;
	puffs.width = PUFFS_SIZE;
	puffs.height = PUFFS_SIZE;
	puffs.depth = PUFFS_SIZE;
	puffs.pixels = gpu::format::RGBA8_UNORM;
	puffs.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
	puffs.name = "cloud shapes";
	drawer.puffs = gpu::texture_make ( drawer.on, puffs );
	shade.width = CLOUDS_SHADE_SIZE;
	shade.height = CLOUDS_SHADE_SIZE;
	shade.pixels = gpu::format::R16_FLOAT;
	shade.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	shade.name = "shadows of clouds";
	drawer.shaded = gpu::texture_make ( drawer.on, shade );
	filter.u = gpu::address::REPEAT;
	filter.v = gpu::address::REPEAT;
	filter.w = gpu::address::REPEAT;
	filter.name = "cloud shapes";
	drawer.filter = gpu::sampler_make ( drawer.on, filter );

	if ( !drawer.puffs.value || !drawer.shaded.value || !drawer.filter.value || !shaders_layouts ( drawer.on, march_stages, 1, drawer.march_layouts ) || !shaders_layouts ( drawer.on, lay_stages, 1, drawer.lay_layouts ) ) {

		drawer.problem = stock::text ( "the pictures and layouts for clouds could not be made" );

		return false;

	}

	items [ 0 ].slot = shaders_binding ( march_code.reflect, "cloud_puffs" );
	items [ 0 ].picture = gpu::texture_view ( drawer.on, drawer.puffs );
	items [ 1 ].slot = shaders_binding ( march_code.reflect, "cloud_filter" );
	items [ 1 ].filter = drawer.filter;
	drawer.seen_binding = shaders_binding ( lay_code.reflect, "cloud_seen" );
	drawer.shapes = gpu::bind_set_make ( drawer.on, drawer.march_layouts [ 3 ], items, 2 );
	desc.vertex = drawer.vertex;
	desc.pixel = drawer.march;
	desc.layout_count = 4;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = meshes.layouts [ i ];

	desc.layouts [ 3 ] = drawer.march_layouts [ 3 ];
	desc.draw_data_size = MESH_DRAW_DATA;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = gpu::format::RGBA16_FLOAT;
	desc.colors [ 1 ] = gpu::format::RGBA16_FLOAT;
	desc.color_count = 2;
	desc.name = "clouds";
	drawer.march_pipeline = gpu::pipeline_make ( drawer.on, desc );
	desc.pixel = drawer.shade;
	desc.colors [ 0 ] = shade.pixels;
	desc.color_count = 1;
	desc.name = shade.name;
	drawer.shade_pipeline = gpu::pipeline_make ( drawer.on, desc );
	desc.pixel = drawer.round;
	desc.colors [ 0 ] = gpu::format::RGBA16_FLOAT;
	desc.name = "sky with clouds";
	drawer.round_pipeline = gpu::pipeline_make ( drawer.on, desc );
	desc = gpu::pipeline_desc ( );
	desc.vertex = drawer.lay_vertex;
	desc.pixel = drawer.lay;
	desc.layout_count = 4;

	for ( int32_t i = 0; i < 4; i++ )
		desc.layouts [ i ] = drawer.lay_layouts [ i ];

	desc.draw_data_size = CLOUDS_LAY_DATA;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = meshes.sky_pipeline.desc.colors [ 0 ];
	desc.color_count = 1;
	desc.blends [ 0 ].on = true;
	desc.blends [ 0 ].color_from = gpu::blend_factor::ONE;
	desc.blends [ 0 ].color_to = gpu::blend_factor::SOURCE_ALPHA;
	desc.blends [ 0 ].alpha_from = gpu::blend_factor::ZERO;
	desc.blends [ 0 ].alpha_to = gpu::blend_factor::ONE;
	desc.depth = meshes.sky_pipeline.desc.depth;
	desc.depth_test = false;
	desc.depth_write = false;
	desc.name = "clouds over the sky";
	drawer.lay_pipeline.desc = desc;

	if ( !drawer.shapes.value || !drawer.march_pipeline.value || !drawer.shade_pipeline.value || !drawer.round_pipeline.value || !drawer.lay_vertex.value || !drawer.lay.value )
		drawer.problem = stock::text ( "the shaders for clouds could not be made" );

	return drawer.problem.empty ( );

}

void graphics::clouds_end ( cloud_drawer& drawer ) {

	sampling_drop ( drawer.on, drawer.lay_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.march_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.shade_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.round_pipeline );
	gpu::bind_set_destroy ( drawer.on, drawer.shapes );
	gpu::sampler_destroy ( drawer.on, drawer.filter );
	gpu::texture_destroy ( drawer.on, drawer.puffs );
	gpu::texture_destroy ( drawer.on, drawer.shaded );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.march );
	gpu::shader_destroy ( drawer.on, drawer.shade );
	gpu::shader_destroy ( drawer.on, drawer.round );
	gpu::shader_destroy ( drawer.on, drawer.lay_vertex );
	gpu::shader_destroy ( drawer.on, drawer.lay );

	for ( int32_t i = 0; i < 4; i++ ) {

		gpu::bind_layout_destroy ( drawer.on, drawer.march_layouts [ i ] );
		gpu::bind_layout_destroy ( drawer.on, drawer.lay_layouts [ i ] );

	}

	drawer = cloud_drawer ( );

}

bool graphics::clouds_make ( cloud_drawer& drawer, int32_t width, int32_t height, cloud_picture& out ) {

	gpu::texture_desc desc;
	gpu::bind_item item;

	desc.width = ( width + 1 ) / 2;
	desc.height = ( height + 1 ) / 2;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "clouds behind everything";
	out.behind = gpu::texture_make ( drawer.on, desc );
	desc.name = "clouds before solid things";
	out.before = gpu::texture_make ( drawer.on, desc );
	out.width = desc.width;
	out.height = desc.height;
	item.slot = drawer.seen_binding;
	item.picture = gpu::texture_view ( drawer.on, out.behind );
	out.seen = out.behind.value && out.before.value ? gpu::bind_set_make ( drawer.on, drawer.lay_layouts [ 1 ], &item, 1 ) : gpu::bind_set ( );

	return out.seen.value != 0;

}

void graphics::clouds_drop ( gpu::device on, cloud_picture& which ) {

	gpu::bind_set_destroy ( on, which.seen );
	gpu::texture_destroy ( on, which.behind );
	gpu::texture_destroy ( on, which.before );
	which = cloud_picture ( );

}

bool graphics::clouds_wanted ( const scene_view& view ) {

	return view.clouds.on && view.light.output == MESH_OUTPUT_LIT;

}

bool graphics::clouds_shade ( const cloud_layer& layer, const mesh_light& light, cloud_shadow& out ) {

	float length = stock::sqrt ( light.sun [ 0 ] * light.sun [ 0 ] + light.sun [ 1 ] * light.sun [ 1 ] + light.sun [ 2 ] * light.sun [ 2 ] );
	float climb = length > 0.0f ? -light.sun [ 1 ] / length : 0.0f;

	out = cloud_shadow ( );
	out.strength = layer.shadow * stock::clamp ( ( climb - CLOUDS_SHADE_LOW ) / CLOUDS_SHADE_LOW, 0.0f, 1.0f );

	if ( light.sun_color [ 0 ] + light.sun_color [ 1 ] + light.sun_color [ 2 ] <= 0.0f || out.strength <= 0.0f )
		return false;

	out.low = layer.low;
	out.thick = layer.thick;
	out.wide = stock::min ( layer.size * CLOUDS_SHADE_CLOUDS, layer.reach );

	for ( int32_t i = 0; i < 2; i++ ) {

		double texel = static_cast < double > ( out.wide / CLOUDS_SHADE_SIZE );
		double origin = light.origin [ i * 2 ];

		out.lean [ i ] = light.sun [ i * 2 ] / light.sun [ 1 ];
		out.middle [ i ] = static_cast < float > ( stock::floor ( ( origin + static_cast < double > ( out.lean [ i ] * layer.low ) ) / texel ) * texel - origin );

	}

	return true;

}

void graphics::clouds_write ( const cloud_layer& layer, const cloud_shadow& shadow, int32_t width, int32_t height, float* into ) {

	const float rows [ CLOUDS_ROWS * 4 ] = {
		layer.low, layer.thick, 1.0f / ( layer.size * CLOUDS_TILE ), layer.reach,
		layer.place [ 0 ], layer.place [ 1 ], layer.cover, layer.uneven,
		layer.color [ 0 ], layer.color [ 1 ], layer.color [ 2 ], layer.density,
		layer.ragged, static_cast < float > ( layer.steps ), static_cast < float > ( width ), static_cast < float > ( height ),
		layer.sea, layer.over ? 1.0f : 0.0f, 0.0f, 0.0f,
		shadow.middle [ 0 ], shadow.middle [ 1 ], shadow.wide, 1.0f / CLOUDS_SHADE_SIZE
	};

	for ( float one : rows )
		*into++ = one;

}

bool graphics::clouds_pass ( cloud_drawer& drawer, gpu::commands list, const gpu::view* into, int32_t count, int32_t width, int32_t height, gpu::pipeline by, gpu::bind_set lit, const float* constants, const char* name ) {

	gpu::pass_desc pass;

	for ( int32_t i = 0; i < count; i++ ) {

		pass.colors [ i ].target = into [ i ];
		pass.colors [ i ].load = gpu::load_choice::DISCARD;

	}

	pass.color_count = count;
	pass.width = width;
	pass.height = height;
	pass.name = name;

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( width ), static_cast < float > ( height ) );
	gpu::scissor_set ( list, 0, 0, width, height );

	bool fine = gpu::pipeline_set ( list, by ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 1, lit ) && gpu::bind_set_use ( list, 3, drawer.shapes ) && gpu::draw ( list, 3 );

	gpu::pass_end ( list );

	return fine;

}

bool graphics::clouds_fill ( cloud_drawer& drawer, gpu::commands list ) {

	if ( drawer.filled )
		return true;

	stock::list < uint8_t > puffs;

	puffs_fill ( puffs );
	drawer.filled = gpu::upload_to_texture ( list, drawer.puffs, 0, 0, puffs.data ( ), 0 );

	return drawer.filled;

}

gpu::bind_set graphics::clouds_lit ( mesh_drawer& meshes, const scene_view& view, const cloud_shadow& shadow, const float* view_projection, int32_t width, int32_t height, float* constants ) {

	int64_t offset = 0;
	bool overcasts = meshes.overcasts;

	meshes_constants ( view_projection, view.eye, view.light, constants );
	meshes.extra_bytes = CLOUDS_ROWS * 16;
	meshes.overcasts = false;

	bool fine = meshes_lamps_write ( meshes, view_projection, view.eye, view.light, offset, constants [ 31 ] );
	gpu::bind_set lit;

	meshes.extra_bytes = 0;

	if ( fine ) {

		clouds_write ( view.clouds, shadow, width, height, meshes.extra );
		constants [ 27 ] = static_cast < float > ( meshes.extra_at / 16 );
		lit = meshes_lamp_set ( meshes, offset, gpu::texture ( ) );

	}

	meshes.overcasts = overcasts;

	return lit;

}

bool graphics::clouds_round ( cloud_drawer& drawer, mesh_drawer& meshes, gpu::commands list, const scene_view& view, gpu::view into, int32_t width ) {

	float constants [ MESH_DRAW_DATA / 4 ];

	if ( !clouds_fill ( drawer, list ) )
		return false;

	gpu::bind_set lit = clouds_lit ( meshes, view, cloud_shadow ( ), view.view_projection, width, width / 2, constants );

	return lit.value && clouds_pass ( drawer, list, &into, 1, width, width / 2, drawer.round_pipeline, lit, constants, "sky with clouds" );

}

bool graphics::clouds_draw ( cloud_drawer& drawer, mesh_drawer& meshes, gpu::commands list, const scene_view& view, const float* view_projection, int32_t width, int32_t height, cloud_picture& into ) {

	tools::mark_scope marked ( "clouds", tools::mark_group::PASS );

	if ( !clouds_fill ( drawer, list ) )
		return false;

	float constants [ MESH_DRAW_DATA / 4 ];
	cloud_shadow shadow;
	bool shades = clouds_shade ( view.clouds, view.light, shadow );
	gpu::bind_set lit = clouds_lit ( meshes, view, shadow, view_projection, width, height, constants );
	const gpu::view seen [ 2 ] = { gpu::texture_view ( drawer.on, into.behind ), gpu::texture_view ( drawer.on, into.before ) };
	const gpu::view shaded = gpu::texture_view ( drawer.on, drawer.shaded );

	bool fine = lit.value && clouds_pass ( drawer, list, seen, 2, into.width, into.height, drawer.march_pipeline, lit, constants, "clouds" ) && ( !shades || clouds_pass ( drawer, list, &shaded, 1, CLOUDS_SHADE_SIZE, CLOUDS_SHADE_SIZE, drawer.shade_pipeline, lit, constants, "shadows of clouds" ) );

	meshes.shading = shades ? shadow : cloud_shadow ( );
	meshes.cloud_shade = shades ? drawer.shaded : gpu::texture ( );

	return fine;

}

bool graphics::clouds_draw_sky ( cloud_drawer& drawer, gpu::commands list, const cloud_picture& from, int32_t samples ) {

	const float size [ CLOUDS_LAY_DATA / 4 ] = { static_cast < float > ( from.width ), static_cast < float > ( from.height ), 0.0f, 0.0f };

	return gpu::pipeline_set ( list, sampling_take ( drawer.on, drawer.lay_pipeline, samples ) ) && gpu::draw_data ( list, size, CLOUDS_LAY_DATA ) && gpu::bind_set_use ( list, 1, from.seen ) && gpu::draw ( list, 3 );

}