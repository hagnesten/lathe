#include "graphics/mixing/mixing.h"
#include "graphics/shaders/shaders.h"
#include "stock/strings/writer/writer.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::mixing_source =
	"struct mesh_shown {\n"
	"\tfloat4 color : target0;\n"
	"\tfloat4 weighed : target1;\n"
	"\tuint covered : coverage;\n"
	"}\n"
	"\n"
	"mesh_shown mixing_shown ( float4 color, float3 from_eye ) {\n"
	"\tmesh_shown out;\n"
	"\tout.covered = 0xffffffffu;\n"
	"\tfloat near = 8.0 / max ( length ( from_eye ), 0.001 );\n"
	"\tout.color = color;\n"
	"\tout.weighed = float4 ( min ( color.rgb, float3 ( 500.0 ) ), 1.0 ) * ( color.a * clamp ( near * near * near, 0.01, 64.0 ) );\n"
	"\treturn out;\n"
	"}\n"
	"\n";

constinit const char* const graphics::mixing_shader_source =
	"struct mixing_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"}\n"
	"\n"
	"[draw] uniform mixing_knobs {\n"
	"\tfloat4 a;\n"
	"}\n"
	"\n"
	"[material] texture2d mixing_clear;\n"
	"[material] texture2d mixing_light;\n"
	"[pass] texture2d_samples mixing_clear_samples;\n"
	"[pass] texture2d_samples mixing_light_samples;\n"
	"\n"
	"vertex mixing_to_pixel mixing_vertex ( uint corner : vertex_index ) {\n"
	"\tmixing_to_pixel out;\n"
	"\tfloat2 at = float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) );\n"
	"\tout.position = float4 ( at.x * 2.0 - 1.0, at.y * 2.0 - 1.0, 0, 1 );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float4 mixing_over ( float4 light, float clear ) {\n"
	"\treturn float4 ( light.rgb / max ( light.a, 0.00001 ), 1.0 - clear );\n"
	"}\n"
	"\n"
	"pixel float4 mixing_whole ( mixing_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\treturn mixing_over ( load ( mixing_light, at, 0 ), load ( mixing_clear, at, 0 ).r );\n"
	"}\n"
	"\n"
	"pixel float4 mixing_samples ( mixing_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tint count = int ( mixing_knobs.a.x );\n"
	"\tfloat4 light = float4 ( 0.0 );\n"
	"\tfloat clear = 0.0;\n"
	"\tfor ( int i = 0; i < count; i++ ) {\n"
	"\t\tlight += load ( mixing_light_samples, at, i );\n"
	"\t\tclear += load ( mixing_clear_samples, at, i ).r;\n"
	"\t}\n"
	"\treturn mixing_over ( light, clear / float ( count ) );\n"
	"}";

void graphics::mixing_desc ( gpu::pipeline_desc& desc ) {

	desc.colors [ 0 ] = gpu::format::R16_FLOAT;
	desc.colors [ 1 ] = gpu::format::RGBA16_FLOAT;
	desc.color_count = 2;
	desc.blends [ 0 ].on = true;
	desc.blends [ 0 ].color_from = gpu::blend_factor::ZERO;
	desc.blends [ 0 ].color_to = gpu::blend_factor::ONE_MINUS_SOURCE_ALPHA;
	desc.blends [ 0 ].alpha_from = gpu::blend_factor::ZERO;
	desc.blends [ 0 ].alpha_to = gpu::blend_factor::ONE_MINUS_SOURCE_ALPHA;
	desc.blends [ 1 ].on = true;
	desc.blends [ 1 ].color_from = gpu::blend_factor::ONE;
	desc.blends [ 1 ].color_to = gpu::blend_factor::ONE;
	desc.blends [ 1 ].alpha_from = gpu::blend_factor::ONE;
	desc.blends [ 1 ].alpha_to = gpu::blend_factor::ONE;
	desc.name = "mixed";

}

bool graphics::mixing_begin ( mixing_drawer& drawer, gpu::device on, gpu::format light, gpu::format depth ) {

	const char* const entries [ 2 ] = { "mixing_whole", "mixing_samples" };
	const char* const clears [ 2 ] = { "mixing_clear", "mixing_clear_samples" };
	const char* const lights [ 2 ] = { "mixing_light", "mixing_light_samples" };
	shade::result vertex_code;

	drawer = mixing_drawer ( );
	drawer.on = on;

	if ( !shaders_compile ( mixing_shader_source, "mixing_vertex", vertex_code, drawer.problem ) )
		return false;

	drawer.vertex = shaders_make ( on, vertex_code );

	for ( int32_t i = 0; i < 2; i++ ) {

		shade::result pixel_code;

		if ( !shaders_compile ( mixing_shader_source, entries [ i ], pixel_code, drawer.problem ) )
			return false;

		const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
		gpu::pipeline_desc& desc = drawer.pipelines [ i ].desc;

		drawer.pixels [ i ] = shaders_make ( on, pixel_code );
		drawer.clear_binding [ i ] = shaders_binding ( pixel_code.reflect, clears [ i ] );
		drawer.light_binding [ i ] = shaders_binding ( pixel_code.reflect, lights [ i ] );

		if ( !shaders_layouts ( on, stages, 2, drawer.layouts [ i ] ) || !drawer.vertex.value || !drawer.pixels [ i ].value ) {

			drawer.problem = stock::text ( "the shaders that mix see-through things could not be made" );

			return false;

		}

		desc.vertex = drawer.vertex;
		desc.pixel = drawer.pixels [ i ];
		desc.layout_count = 3;

		for ( int32_t k = 0; k < 3; k++ )
			desc.layouts [ k ] = drawer.layouts [ i ] [ k ];

		desc.draw_data_size = 16;
		desc.shape = gpu::topology::TRIANGLES;
		desc.culling = gpu::cull::NONE;
		desc.colors [ 0 ] = light;
		desc.blends [ 0 ] = gpu::blend_alpha ( );
		desc.color_count = 1;
		desc.depth = depth;
		desc.name = "mixing";

	}

	return true;

}

bool graphics::mixing_ready ( mixing_drawer& drawer, int32_t samples ) {

	return sampling_take ( drawer.on, drawer.pipelines [ samples > 1 ? 1 : 0 ], samples ).value != 0;

}

void graphics::mixing_end ( mixing_drawer& drawer ) {

	for ( int32_t i = 0; i < 2; i++ ) {

		sampling_drop ( drawer.on, drawer.pipelines [ i ] );
		gpu::shader_destroy ( drawer.on, drawer.pixels [ i ] );

		for ( gpu::bind_layout one : drawer.layouts [ i ] )
			gpu::bind_layout_destroy ( drawer.on, one );

	}

	gpu::shader_destroy ( drawer.on, drawer.vertex );
	drawer = mixing_drawer ( );

}

bool graphics::mixing_make ( mixing_drawer& drawer, const gpu::pass_desc& scene, int32_t samples, mixing_picture& out ) {

	int32_t kind = samples > 1 ? 1 : 0;
	gpu::texture_desc desc;
	gpu::bind_item items [ 2 ];

	desc.width = scene.width;
	desc.height = scene.height;
	desc.samples = samples;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COLOR_TARGET;
	desc.pixels = gpu::format::R16_FLOAT;
	desc.name = "what see-through things let by";
	out.clear = gpu::texture_make ( drawer.on, desc );
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.name = "light of see-through things";
	out.light = gpu::texture_make ( drawer.on, desc );

	if ( out.clear.value && out.light.value ) {

		items [ 0 ].slot = drawer.clear_binding [ kind ];
		items [ 0 ].picture = gpu::texture_view ( drawer.on, out.clear );
		items [ 1 ].slot = drawer.light_binding [ kind ];
		items [ 1 ].picture = gpu::texture_view ( drawer.on, out.light );
		out.set = gpu::bind_set_make ( drawer.on, drawer.layouts [ kind ] [ kind ? 1 : 2 ], items, 2 );

	}

	out.width = scene.width;
	out.height = scene.height;
	out.samples = samples;

	if ( out.set.value )
		return true;

	mixing_drop ( drawer, out );

	return false;

}

void graphics::mixing_drop ( mixing_drawer& drawer, mixing_picture& which ) {

	gpu::bind_set_destroy ( drawer.on, which.set );
	gpu::texture_destroy ( drawer.on, which.clear );
	gpu::texture_destroy ( drawer.on, which.light );
	which = mixing_picture ( );

}

bool graphics::mixing_open ( gpu::commands list, mixing_scene& scene, const gpu::pass_desc& over, int32_t samples ) {

	mixing_picture& into = *scene.into;
	gpu::pass_desc pass = over;

	if ( into.width > 0 && ( into.width != over.width || into.height != over.height || into.samples != samples ) )
		mixing_drop ( *scene.by, into );

	gpu::pass_end ( list );

	if ( into.width == 0 && !mixing_make ( *scene.by, over, samples, into ) )
		return false;

	pass.colors [ 0 ] = gpu::pass_target ( );
	pass.colors [ 0 ].target = gpu::texture_view ( scene.by->on, into.clear );
	pass.colors [ 0 ].clear.real [ 0 ] = 1.0f;
	pass.colors [ 1 ] = gpu::pass_target ( );
	pass.colors [ 1 ].target = gpu::texture_view ( scene.by->on, into.light );
	pass.color_count = 2;
	pass.depth.load = gpu::load_choice::LOAD;
	pass.name = "see-through";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( pass.width ), static_cast < float > ( pass.height ) );
	gpu::scissor_set ( list, 0, 0, pass.width, pass.height );

	return true;

}

bool graphics::mixing_close ( gpu::commands list, mixing_scene& scene, gpu::pass_desc& over, int32_t samples ) {

	const float knobs [ 4 ] = { static_cast < float > ( samples ) };
	int32_t kind = samples > 1 ? 1 : 0;

	gpu::pass_end ( list );
	over.colors [ 0 ].load = gpu::load_choice::LOAD;
	over.depth.load = gpu::load_choice::LOAD;

	if ( !gpu::pass_begin ( list, over ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( over.width ), static_cast < float > ( over.height ) );
	gpu::scissor_set ( list, 0, 0, over.width, over.height );

	return gpu::pipeline_set ( list, sampling_take ( scene.by->on, scene.by->pipelines [ kind ], samples ) ) && gpu::draw_data ( list, knobs, 16 ) && gpu::bind_set_use ( list, kind ? 1 : 2, scene.into->set ) && gpu::draw ( list, 3 );

}