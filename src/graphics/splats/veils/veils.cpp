#include "graphics/splats/veils/veils.h"
#include "graphics/shaders/shaders.h"

constinit const char* const graphics::veils_source =
	"struct veil_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"}\n"
	"\n"
	"[draw] uniform veil_knobs {\n"
	"\tfloat4 a;\n"
	"}\n"
	"\n"
	"[material] texture2d veil_light;\n"
	"[pass] texture2d_samples veil_light_samples;\n"
	"\n"
	"vertex veil_to_pixel veil_vertex ( uint corner : vertex_index ) {\n"
	"\tveil_to_pixel out;\n"
	"\tfloat2 at = float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) );\n"
	"\tout.position = float4 ( at.x * 2.0 - 1.0, at.y * 2.0 - 1.0, 0, 1 );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float veil_open ( float tone ) {\n"
	"\treturn tone <= 0.04045 ? tone / 12.92 : pow ( ( tone + 0.055 ) / 1.055, 2.4 );\n"
	"}\n"
	"\n"
	"float4 veil_over ( float4 light ) {\n"
	"\tfloat3 tone = max ( light.rgb / max ( light.a, 0.00001 ), float3 ( 0.0 ) );\n"
	"\treturn float4 ( veil_open ( tone.r ), veil_open ( tone.g ), veil_open ( tone.b ), min ( light.a, 1.0 ) );\n"
	"}\n"
	"\n"
	"pixel float4 veil_whole ( veil_to_pixel from ) {\n"
	"\treturn veil_over ( load ( veil_light, int2 ( from.position.xy ), 0 ) );\n"
	"}\n"
	"\n"
	"pixel float4 veil_samples ( veil_to_pixel from ) {\n"
	"\tint count = int ( veil_knobs.a.x );\n"
	"\tfloat4 light = float4 ( 0.0 );\n"
	"\tfor ( int i = 0; i < count; i++ )\n"
	"\t\tlight += load ( veil_light_samples, int2 ( from.position.xy ), i );\n"
	"\treturn veil_over ( light / float ( count ) );\n"
	"}";

bool graphics::veils_begin ( veil_drawer& drawer, gpu::device on, gpu::format light, gpu::format depth, stock::text& problem ) {

	const char* const entries [ VEILS_KINDS ] = { "veil_whole", "veil_samples" };
	const char* const names [ VEILS_KINDS ] = { "veil_light", "veil_light_samples" };
	shade::result vertex_code;

	drawer = veil_drawer ( );
	drawer.on = on;

	if ( !shaders_compile ( veils_source, "veil_vertex", vertex_code, problem ) )
		return false;

	drawer.vertex = shaders_make ( on, vertex_code );

	for ( int32_t i = 0; i < VEILS_KINDS; i++ ) {

		shade::result pixel_code;

		if ( !shaders_compile ( veils_source, entries [ i ], pixel_code, problem ) )
			return false;

		const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
		gpu::pipeline_desc& desc = drawer.pipelines [ i ].desc;

		drawer.pixels [ i ] = shaders_make ( on, pixel_code );
		drawer.bindings [ i ] = shaders_binding ( pixel_code.reflect, names [ i ] );

		if ( !shaders_layouts ( on, stages, 2, drawer.layouts [ i ] ) || !drawer.vertex.value || !drawer.pixels [ i ].value ) {

			problem = stock::text ( "the shaders that lay splats over the scene could not be made" );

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
		desc.name = "splats over the scene";

	}

	return true;

}

void graphics::veils_end ( veil_drawer& drawer ) {

	for ( int32_t i = 0; i < VEILS_KINDS; i++ ) {

		sampling_drop ( drawer.on, drawer.pipelines [ i ] );
		gpu::shader_destroy ( drawer.on, drawer.pixels [ i ] );

		for ( gpu::bind_layout one : drawer.layouts [ i ] )
			gpu::bind_layout_destroy ( drawer.on, one );

	}

	gpu::shader_destroy ( drawer.on, drawer.vertex );
	drawer = veil_drawer ( );

}

bool graphics::veils_make ( veil_drawer& drawer, int32_t width, int32_t height, int32_t samples, veil_picture& out ) {

	int32_t kind = samples > 1 ? 1 : 0;
	gpu::texture_desc desc;
	gpu::bind_item item;

	desc.width = width;
	desc.height = height;
	desc.samples = samples;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COLOR_TARGET;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.name = "splats";
	out.light = gpu::texture_make ( drawer.on, desc );

	if ( out.light.value ) {

		item.slot = drawer.bindings [ kind ];
		item.picture = gpu::texture_view ( drawer.on, out.light );
		out.set = gpu::bind_set_make ( drawer.on, drawer.layouts [ kind ] [ kind ? 1 : 2 ], &item, 1 );

	}

	out.width = width;
	out.height = height;
	out.samples = samples;

	if ( out.set.value )
		return true;

	veils_drop ( drawer.on, out );

	return false;

}

void graphics::veils_drop ( gpu::device on, veil_picture& which ) {

	gpu::bind_set_destroy ( on, which.set );
	gpu::texture_destroy ( on, which.light );
	which = veil_picture ( );

}

bool graphics::veils_open ( veil_drawer& drawer, gpu::commands list, veil_picture& into, const gpu::pass_desc& over, int32_t samples ) {

	gpu::pass_desc pass = over;

	if ( into.width > 0 && ( into.width != over.width || into.height != over.height || into.samples != samples ) )
		veils_drop ( drawer.on, into );

	if ( into.width == 0 && !veils_make ( drawer, over.width, over.height, samples, into ) )
		return false;

	gpu::pass_end ( list );
	pass.colors [ 0 ] = gpu::pass_target ( );
	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, into.light );
	pass.color_count = 1;
	pass.depth.load = gpu::load_choice::LOAD;
	pass.name = "splats";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( pass.width ), static_cast < float > ( pass.height ) );
	gpu::scissor_set ( list, 0, 0, pass.width, pass.height );

	return true;

}

bool graphics::veils_close ( veil_drawer& drawer, gpu::commands list, const veil_picture& from, gpu::pass_desc& over, int32_t samples ) {

	const float knobs [ 4 ] = { static_cast < float > ( samples ) };
	int32_t kind = samples > 1 ? 1 : 0;

	gpu::pass_end ( list );
	over.colors [ 0 ].load = gpu::load_choice::LOAD;
	over.depth.load = gpu::load_choice::LOAD;

	if ( !gpu::pass_begin ( list, over ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( over.width ), static_cast < float > ( over.height ) );
	gpu::scissor_set ( list, 0, 0, over.width, over.height );

	return gpu::pipeline_set ( list, sampling_take ( drawer.on, drawer.pipelines [ kind ], samples ) ) && gpu::draw_data ( list, knobs, 16 ) && gpu::bind_set_use ( list, kind ? 1 : 2, from.set ) && gpu::draw ( list, 3 );

}