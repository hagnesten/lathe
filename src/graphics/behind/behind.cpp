#include "graphics/behind/behind.h"
#include "graphics/shaders/shaders.h"
#include "stock/math/scalar/scalar.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::behind_shader_source =
	"struct behind_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 uv;\n"
	"}\n"
	"\n"
	"[draw] uniform behind_knobs {\n"
	"\tfloat4 step;\n"
	"}\n"
	"\n"
	"[material] texture2d behind_light;\n"
	"[material] sampler behind_filter;\n"
	"\n"
	"vertex behind_to_pixel behind_vertex ( uint corner : vertex_index ) {\n"
	"\tbehind_to_pixel out;\n"
	"\tfloat2 at = float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) );\n"
	"\tout.position = float4 ( at.x * 2.0 - 1.0, 1.0 - at.y * 2.0, 0, 1 );\n"
	"\tout.uv = at;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 behind_pixel ( behind_to_pixel from ) {\n"
	"\tfloat4 sum = float4 ( 0.0 );\n"
	"\tfor ( int i = 0; i < 4; i++ )\n"
	"\t\tsum += sample_level ( behind_light, behind_filter, from.uv + float2 ( ( i & 1 ) == 0 ? -1.0 : 1.0, i < 2 ? -1.0 : 1.0 ) * behind_knobs.step.xy, 0 );\n"
	"\treturn sum * 0.25;\n"
	"}";

bool graphics::behind_begin ( behind_drawer& drawer, gpu::device on, gpu::format light ) {

	drawer = behind_drawer ( );
	drawer.on = on;

	shade::result vertex_code;
	shade::result pixel_code;

	if ( !shaders_compile ( behind_shader_source, "behind_vertex", vertex_code, drawer.problem ) || !shaders_compile ( behind_shader_source, "behind_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::pipeline_desc desc;
	gpu::sampler_desc filter;

	filter.u = gpu::address::CLAMP;
	filter.v = gpu::address::CLAMP;
	filter.name = "behind";
	drawer.filter = gpu::sampler_make ( on, filter );
	drawer.vertex = shaders_make ( on, vertex_code );
	drawer.pixel = shaders_make ( on, pixel_code );
	drawer.binding = shaders_binding ( pixel_code.reflect, "behind_light" );
	drawer.filter_binding = shaders_binding ( pixel_code.reflect, "behind_filter" );

	if ( !shaders_layouts ( on, stages, 2, drawer.layouts ) || !drawer.vertex.value || !drawer.pixel.value || !drawer.filter.value ) {

		drawer.problem = stock::text ( "the shaders that copy what is behind glass could not be made" );

		return false;

	}

	desc.vertex = drawer.vertex;
	desc.pixel = drawer.pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = drawer.layouts [ i ];

	desc.draw_data_size = 16;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = light;
	desc.color_count = 1;
	desc.name = "behind";
	drawer.pipeline = gpu::pipeline_make ( on, desc );

	if ( !drawer.pipeline.value )
		drawer.problem = stock::text ( "the pipeline that copies what is behind glass could not be made" );

	return drawer.pipeline.value != 0;

}

void graphics::behind_end ( behind_drawer& drawer ) {

	gpu::pipeline_destroy ( drawer.on, drawer.pipeline );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.pixel );
	gpu::sampler_destroy ( drawer.on, drawer.filter );

	for ( gpu::bind_layout one : drawer.layouts )
		gpu::bind_layout_destroy ( drawer.on, one );

	drawer = behind_drawer ( );

}

bool graphics::behind_make ( behind_drawer& drawer, gpu::texture light, int32_t width, int32_t height, behind_picture& out ) {

	gpu::texture_desc desc = *gpu::texture_about ( drawer.on, light );

	desc.mips = 1;

	while ( desc.mips < BEHIND_MIPS_MOST && stock::min ( width, height ) >> desc.mips > 1 )
		desc.mips++;

	desc.name = "behind glass";
	out.picture = gpu::texture_make ( drawer.on, desc );
	out.mips = desc.mips;
	out.width = width;
	out.height = height;

	bool fine = out.picture.value != 0;

	for ( int32_t i = 0; fine && i < out.mips; i++ ) {

		gpu::view_desc level;
		gpu::bind_item items [ 2 ];

		level.of = out.picture;
		level.first_mip = i;
		level.mips = 1;
		out.levels [ i ] = gpu::view_make ( drawer.on, level );
		items [ 0 ].slot = drawer.binding;
		items [ 0 ].picture = i == 0 ? gpu::texture_view ( drawer.on, light ) : out.levels [ i - 1 ];
		items [ 1 ].slot = drawer.filter_binding;
		items [ 1 ].filter = drawer.filter;
		out.sources [ i ] = gpu::bind_set_make ( drawer.on, drawer.layouts [ 2 ], items, 2 );
		fine = out.levels [ i ].value && out.sources [ i ].value;

	}

	if ( !fine )
		behind_drop ( drawer, out );

	return fine;

}

void graphics::behind_drop ( behind_drawer& drawer, behind_picture& which ) {

	for ( int32_t i = 0; i < which.mips; i++ ) {

		gpu::bind_set_destroy ( drawer.on, which.sources [ i ] );
		gpu::view_destroy ( drawer.on, which.levels [ i ] );

	}

	gpu::texture_destroy ( drawer.on, which.picture );
	which = behind_picture ( );

}

bool graphics::behind_fill ( gpu::commands list, behind_drawer& drawer, behind_picture& into ) {

	tools::mark_scope marked ( "behind glass", tools::mark_group::PASS );
	bool fine = true;

	for ( int32_t i = 0; fine && i < into.mips; i++ ) {

		int32_t width = gpu::texture_mip_size ( into.width, i );
		int32_t height = gpu::texture_mip_size ( into.height, i );
		float reach = i == 0 ? 0.0f : 1.0f;
		const float step [ 4 ] = { reach / static_cast < float > ( gpu::texture_mip_size ( into.width, i - 1 ) ), reach / static_cast < float > ( gpu::texture_mip_size ( into.height, i - 1 ) ) };
		gpu::pass_desc pass;

		pass.colors [ 0 ].target = into.levels [ i ];
		pass.colors [ 0 ].load = gpu::load_choice::DISCARD;
		pass.color_count = 1;
		pass.width = width;
		pass.height = height;
		pass.name = "behind glass";
		fine = gpu::pass_begin ( list, pass );

		if ( !fine )
			break;

		gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( width ), static_cast < float > ( height ) );
		gpu::scissor_set ( list, 0, 0, width, height );
		fine = gpu::pipeline_set ( list, drawer.pipeline ) && gpu::draw_data ( list, step, 16 ) && gpu::bind_set_use ( list, 2, into.sources [ i ] ) && gpu::draw ( list, 3 );
		gpu::pass_end ( list );

	}

	return fine;

}

bool graphics::behind_take ( gpu::commands list, behind_scene& scene ) {

	behind_drawer& drawer = *scene.by;
	behind_picture& into = *scene.into;
	bool fine = behind_stop ( list, scene ) && ( into.mips > 0 || behind_make ( drawer, scene.light, scene.pass.width, scene.pass.height, into ) ) && behind_fill ( list, drawer, into );

	return behind_go ( list, scene ) && fine;

}

bool graphics::behind_stop ( gpu::commands list, behind_scene& scene ) {

	gpu::pass_end ( list );

	return scene.samples == 1 || resolving_draw ( *scene.resolving, list, scene.samples_set, scene.light, scene.pass.width, scene.pass.height, scene.samples, scene.gain );

}

bool graphics::behind_go ( gpu::commands list, behind_scene& scene ) {

	scene.pass.colors [ 0 ].load = gpu::load_choice::LOAD;
	scene.pass.depth.load = gpu::load_choice::LOAD;

	if ( !gpu::pass_begin ( list, scene.pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( scene.pass.width ), static_cast < float > ( scene.pass.height ) );
	gpu::scissor_set ( list, 0, 0, scene.pass.width, scene.pass.height );

	return true;

}