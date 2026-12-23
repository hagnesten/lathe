#include "graphics/fogs/fogs.h"
#include "graphics/meshes/meshes.h"
#include "graphics/shaders/shaders.h"
#include "graphics/skies/skies.h"
#include "gpu/drawing/drawing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::fogs_share_source =
	"float fog_share ( float climb, float reach, float high, float4 knobs, float most ) {\n"
	"\tif ( reach <= knobs.w )\n"
	"\t\treturn 0.0;\n"
	"\tfloat thins = knobs.y * climb;\n"
	"\tfloat near = knobs.y * ( knobs.z - high ) - thins * knobs.w;\n"
	"\tfloat gone = thins * ( reach - knobs.w );\n"
	"\tfloat met = exp ( min ( near, 40.0 ) );\n"
	"\tif ( abs ( gone ) > 0.001 )\n"
	"\t\tmet *= ( 1.0 - exp ( -max ( gone, -40.0 ) ) ) / thins;\n"
	"\telse\n"
	"\t\tmet *= reach - knobs.w;\n"
	"\treturn most * ( 1.0 - exp ( -max ( met * knobs.x, 0.0 ) ) );\n"
	"}\n"
	"\n"
	"float3 fog_color ( float3 ray, float3 toward_sun, float3 color, float4 glow ) {\n"
	"\treturn color + glow.rgb * pow ( max ( dot ( ray, toward_sun ), 0.0 ), glow.w );\n"
	"}\n"
	"\n";

constinit const char* const graphics::fogs_source =
	"float3 fog_over ( float3 color, float3 world, bool adds ) {\n"
	"\tfloat4 knobs = mesh_lamps [ 45u ];\n"
	"\tif ( knobs.x <= 0.0 )\n"
	"\t\treturn color;\n"
	"\tfloat4 tint = mesh_lamps [ 46u ];\n"
	"\tfloat reach;\n"
	"\tfloat3 ray = mesh_ray ( world, reach );\n"
	"\treach = dot ( world - mesh_camera.eye.xyz, ray );\n"
	"\tfloat share = fog_share ( ray.y, reach, world.y - ray.y * reach, knobs, tint.w );\n"
	"\tif ( adds )\n"
	"\t\treturn color * ( 1.0 - share );\n"
	"\treturn lerp ( color, fog_color ( ray, normalize ( -mesh_camera.sun.xyz ), tint.rgb, mesh_lamps [ 47u ] ), share );\n"
	"}\n"
	"\n";

constinit const char* const graphics::fogs_sky_source =
	"[draw] uniform fog_camera {\n"
	"\tfloat4 across;\n"
	"\tfloat4 upward;\n"
	"\tfloat4 ahead;\n"
	"\tfloat4 sun;\n"
	"\tfloat4 knobs;\n"
	"\tfloat4 tint;\n"
	"\tfloat4 glow;\n"
	"}\n"
	"\n"
	"struct fog_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 at;\n"
	"}\n"
	"\n"
	"vertex fog_to_pixel fog_vertex ( uint corner : vertex_index ) {\n"
	"\tfog_to_pixel out;\n"
	"\tfloat2 at = float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) ) * 2.0 - 1.0;\n"
	"\tout.position = float4 ( at.x, at.y, 0, 1 );\n"
	"\tout.at = at;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 fog_pixel ( fog_to_pixel from ) {\n"
	"\tfloat3 look = normalize ( fog_camera.across.xyz * from.at.x + fog_camera.upward.xyz * from.at.y + fog_camera.ahead.xyz );\n"
	"\treturn float4 ( fog_color ( look, fog_camera.sun.xyz, fog_camera.tint.rgb, fog_camera.glow ), fog_share ( look.y, 1000000.0, fog_camera.sun.w, fog_camera.knobs, fog_camera.tint.w ) );\n"
	"}\n";

bool graphics::fogs_soften ( const mesh_light& light, const float* view_projection ) {

	bool flat = view_projection [ 3 ] == 0.0f && view_projection [ 7 ] == 0.0f && view_projection [ 11 ] == 0.0f;

	return !flat && light.output == MESH_OUTPUT_LIT && light.fog.density > 0.0f && light.fog.haze > 0.0f;

}

bool graphics::fogs_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth ) {

	shade::result vertex_code;
	shade::result pixel_code;
	stock::text source = stock::writer ( ).add ( fogs_share_source ).add ( fogs_sky_source ).take ( );

	if ( !shaders_compile ( source.get ( ), "fog_vertex", vertex_code, drawer.problem ) || !shaders_compile ( source.get ( ), "fog_pixel", pixel_code, drawer.problem ) )
		return false;

	gpu::pipeline_desc desc;

	desc.vertex = shaders_make ( on, vertex_code );
	desc.pixel = shaders_make ( on, pixel_code );
	desc.draw_data_size = FOGS_DRAW_DATA;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = color;
	desc.color_count = 1;
	desc.blends [ 0 ] = gpu::blend_alpha ( );
	desc.depth = depth;
	desc.depth_test = false;
	desc.depth_write = false;
	desc.name = "fog";
	drawer.fog_pipeline.desc = desc;

	if ( desc.vertex.value && desc.pixel.value )
		return true;

	drawer.problem = stock::text ( "the fog shaders could not be made" );

	return false;

}

void graphics::fogs_end ( mesh_drawer& drawer ) {

	sampling_drop ( drawer.on, drawer.fog_pipeline );
	gpu::shader_destroy ( drawer.on, drawer.fog_pipeline.desc.vertex );
	gpu::shader_destroy ( drawer.on, drawer.fog_pipeline.desc.pixel );

}

void graphics::fogs_head ( const mesh_light& light, float* out ) {

	const fog_state& fog = light.fog;

	out [ 0 ] = fog.density;
	out [ 1 ] = fog.thinning;
	out [ 2 ] = static_cast < float > ( fog.height - light.origin [ 1 ] );
	out [ 3 ] = fog.start;
	out [ 7 ] = fog.most;
	out [ 11 ] = fog.focus;

	for ( int32_t c = 0; c < 3; c++ ) {

		out [ 4 + c ] = fog.color [ c ];
		out [ 8 + c ] = light.sun_color [ c ] * fog.sun;

	}

}

bool graphics::fogs_draw_sky ( mesh_drawer& drawer, gpu::commands list, const mesh_light& light, const float* view_projection, const float* eye ) {

	float sky [ MESH_SKY_DRAW_DATA / 4 ] = { };
	float data [ FOGS_DRAW_DATA / 4 ] = { };

	skies_data ( light, view_projection, eye, sky );
	stock::bytes_copy ( data, sky, 60 );
	data [ 15 ] = eye [ 1 ];
	fogs_head ( light, data + 16 );

	return gpu::pipeline_set ( list, sampling_take ( drawer.on, drawer.fog_pipeline, drawer.samples ) ) && gpu::draw_data ( list, data, FOGS_DRAW_DATA ) && gpu::draw ( list, 3 );

}