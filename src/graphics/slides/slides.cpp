#include "graphics/slides/slides.h"
#include "graphics/meshes/meshes.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "stock/strings/text/text.h"

constinit const char* const graphics::slides_shader_source =
	"struct slide_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 uv;\n"
	"}\n"
	"\n"
	"[material] texture2d slide_from;\n"
	"[material] sampler slide_filter;\n"
	"\n"
	"vertex slide_to_pixel slide_vertex ( uint corner : vertex_index ) {\n"
	"\tslide_to_pixel out;\n"
	"\tfloat2 at = float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) );\n"
	"\tout.position = float4 ( at.x * 2.0 - 1.0, 1.0 - at.y * 2.0, 0, 1 );\n"
	"\tout.uv = at;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 slide_fill ( slide_to_pixel from ) {\n"
	"\tfloat4 seen = sample_level ( slide_from, slide_filter, from.uv, 0 );\n"
	"\treturn float4 ( max ( seen.rgb, float3 ( 0, 0, 0 ) ) * saturate ( seen.a ), 1.0 );\n"
	"}\n"
	"\n"
	"pixel float4 slide_shrink ( slide_to_pixel from ) {\n"
	"\treturn sample_level ( slide_from, slide_filter, from.uv, 0 );\n"
	"}\n";

bool graphics::slides_begin ( mesh_drawer& drawer ) {

	slide_drawer& by = drawer.slides;
	shade::result vertex_code;
	shade::result fill_code;
	shade::result shrink_code;

	if ( by.tried )
		return by.fill_pipeline.value && by.shrink_pipeline.value;

	by.tried = true;

	if ( !shaders_compile ( slides_shader_source, "slide_vertex", vertex_code, drawer.problem ) || !shaders_compile ( slides_shader_source, "slide_fill", fill_code, drawer.problem ) || !shaders_compile ( slides_shader_source, "slide_shrink", shrink_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &fill_code.reflect };

	by.vertex = shaders_make ( drawer.on, vertex_code );
	by.fill = shaders_make ( drawer.on, fill_code );
	by.shrink = shaders_make ( drawer.on, shrink_code );
	by.picture = shaders_binding ( fill_code.reflect, "slide_from" );
	by.filter = shaders_binding ( fill_code.reflect, "slide_filter" );

	if ( shaders_layouts ( drawer.on, stages, 2, by.layouts ) ) {

		by.fill_pipeline = slides_pipeline ( drawer, by.fill );
		by.shrink_pipeline = slides_pipeline ( drawer, by.shrink );

	}

	if ( !by.fill_pipeline.value || !by.shrink_pipeline.value )
		drawer.problem = stock::text ( "the pipelines that shine live pictures could not be made" );

	return by.fill_pipeline.value && by.shrink_pipeline.value;

}

gpu::pipeline graphics::slides_pipeline ( const mesh_drawer& drawer, gpu::shader pixel ) {

	gpu::pipeline_desc desc;

	desc.vertex = drawer.slides.vertex;
	desc.pixel = pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = drawer.slides.layouts [ i ];

	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = gpu::format::RGBA16_FLOAT;
	desc.color_count = 1;
	desc.name = "slides";

	return gpu::pipeline_make ( drawer.on, desc );

}

bool graphics::slides_pass ( mesh_drawer& drawer, gpu::commands list, gpu::view from, gpu::pipeline by, int32_t layer, int32_t level ) {

	int32_t across = gpu::texture_mip_size ( LAMPSHADES_SIDE, level );
	gpu::bind_item items [ 2 ];
	gpu::view_desc into;
	gpu::pass_desc pass;

	items [ 0 ].slot = drawer.slides.picture;
	items [ 0 ].picture = from;
	items [ 1 ].slot = drawer.slides.filter;
	items [ 1 ].filter = drawer.picture_clamp;
	into.of = drawer.lampshade_pictures;
	into.first_mip = level;
	into.mips = 1;
	into.first_layer = layer;
	into.layers = 1;

	gpu::bind_set seen = gpu::bind_set_make ( drawer.on, drawer.slides.layouts [ 2 ], items, 2 );
	gpu::view target = gpu::view_make ( drawer.on, into );

	pass.colors [ 0 ].target = target;
	pass.colors [ 0 ].load = gpu::load_choice::DISCARD;
	pass.color_count = 1;
	pass.width = across;
	pass.height = across;
	pass.name = "slide";

	bool fine = seen.value && target.value && gpu::pass_begin ( list, pass );

	if ( fine ) {

		gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( across ), static_cast < float > ( across ) );
		gpu::scissor_set ( list, 0, 0, across, across );
		fine = gpu::pipeline_set ( list, by ) && gpu::bind_set_use ( list, 2, seen ) && gpu::draw ( list, 3 );
		gpu::pass_end ( list );

	}

	gpu::view_destroy ( drawer.on, target );
	gpu::bind_set_destroy ( drawer.on, seen );

	return fine;

}

bool graphics::slides_paint ( mesh_drawer& drawer, gpu::commands list, gpu::texture from, int32_t layer ) {

	bool fine = slides_pass ( drawer, list, gpu::texture_view ( drawer.on, from ), drawer.slides.fill_pipeline, layer, 0 );

	for ( int32_t level = 1; fine && level < LAMPSHADES_LEVELS; level++ ) {

		gpu::view_desc above;

		above.of = drawer.lampshade_pictures;
		above.first_mip = level - 1;
		above.mips = 1;
		above.first_layer = layer;
		above.layers = 1;

		gpu::view seen = gpu::view_make ( drawer.on, above );

		fine = slides_pass ( drawer, list, seen, drawer.slides.shrink_pipeline, layer, level );
		gpu::view_destroy ( drawer.on, seen );

	}

	return fine;

}

bool graphics::slides_run ( mesh_drawer& drawer, gpu::commands list ) {

	bool fine = true;

	for ( int32_t i = 0; fine && i < drawer.lampshades.count ( ); i++ ) {

		lampshade& one = drawer.lampshades [ i ];

		if ( !one.live )
			continue;

		gpu::texture from = living_found ( drawer, stock::text ( one.path.get ( ) ) );

		one.loaded = from.value && slides_begin ( drawer );
		fine = !one.loaded || slides_paint ( drawer, list, from, i );

	}

	return fine;

}

void graphics::slides_end ( mesh_drawer& drawer ) {

	slide_drawer& by = drawer.slides;

	gpu::pipeline_destroy ( drawer.on, by.fill_pipeline );
	gpu::pipeline_destroy ( drawer.on, by.shrink_pipeline );
	gpu::shader_destroy ( drawer.on, by.vertex );
	gpu::shader_destroy ( drawer.on, by.fill );
	gpu::shader_destroy ( drawer.on, by.shrink );

	for ( gpu::bind_layout one : by.layouts )
		gpu::bind_layout_destroy ( drawer.on, one );

	by = slide_drawer ( );

}