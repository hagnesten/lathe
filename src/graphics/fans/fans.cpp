#include "graphics/fans/fans.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

constinit const char* const graphics::fan_shader_source =
	STENCIL_PLAIN
	"struct fan_point {\n"
	"\tfloat2 at;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 tint;\n"
	"}\n"
	"\n"
	"[draw] uniform fan_camera {\n"
	"\tfloat4x4 view;\n"
	"\tfloat4 cut;\n"
	"}\n"
	"\n"
	"[material] texture2d fan_page;\n"
	"[material] sampler fan_filter;\n"
	"\n"
	"struct fan_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 tint;\n"
	"}\n"
	"\n"
	"vertex fan_to_pixel fan_vertex ( fan_point from ) {\n"
	"\tfan_to_pixel out;\n"
	"\tout.position = fan_camera.view * float4 ( from.at, 0, 1 );\n"
	"\tout.uv = from.uv;\n"
	"\tout.tint = from.tint;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 fan_pixel ( fan_to_pixel from ) {\n"
	"\tfloat4 seen = sample ( fan_page, fan_filter, from.uv ) * from.tint;\n"
	"\treturn float4 ( seen.rgb, seen.a * stencil_share ( from.position.xy, fan_camera.cut ) );\n"
	"}";

bool graphics::fans_begin ( fan_drawer& drawer, gpu::device on, gpu::format target, const gpu::blend_desc& blend, bool smooth ) {

	drawer = fan_drawer ( );
	drawer.on = on;
	drawer.memory.name = "fan vertices";

	shade::result vertex_code;
	shade::result pixel_code;

	if ( !shaders_compile ( fan_shader_source, "fan_vertex", vertex_code, drawer.problem ) || !shaders_compile ( fan_shader_source, "fan_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::sampler_desc filter;
	gpu::pipeline_desc desc;

	drawer.vertex = shaders_make ( on, vertex_code );
	drawer.pixel = shaders_make ( on, pixel_code );
	drawer.page_binding = shaders_binding ( pixel_code.reflect, "fan_page" );
	drawer.filter_binding = shaders_binding ( pixel_code.reflect, "fan_filter" );
	filter.larger = smooth ? gpu::filter::LINEAR : gpu::filter::NEAREST;
	filter.smaller = filter.larger;
	filter.between_mips = filter.larger;
	filter.u = gpu::address::CLAMP;
	filter.v = gpu::address::CLAMP;
	filter.name = "fans";
	drawer.filter = gpu::sampler_make ( on, filter );

	if ( !shaders_layouts ( on, stages, 2, drawer.layouts ) || !drawer.vertex.value || !drawer.pixel.value || !drawer.filter.value ) {

		drawer.problem = stock::text ( "the fan shaders, layouts or sampler could not be made" );

		return false;

	}

	desc.vertex = drawer.vertex;
	desc.pixel = drawer.pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = drawer.layouts [ i ];

	desc.draw_data_size = FAN_DRAW_DATA;
	desc.streams [ 0 ].stride = FAN_VERTEX_BYTES;
	desc.streams [ 0 ].per_instance = false;
	desc.stream_count = 1;
	desc.attributes [ 0 ] = gpu::vertex_attribute { 0, 0, gpu::vertex_format::FLOAT2, 0 };
	desc.attributes [ 1 ] = gpu::vertex_attribute { 1, 0, gpu::vertex_format::FLOAT2, 8 };
	desc.attributes [ 2 ] = gpu::vertex_attribute { 2, 0, gpu::vertex_format::UNORM8X4, 16 };
	desc.attribute_count = 3;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = target;
	desc.blends [ 0 ] = blend;
	desc.color_count = 1;
	desc.name = "fans";
	drawer.pipeline = gpu::pipeline_make ( on, desc );
	stencils_note ( drawer.gate, desc, fan_shader_source, "fan_vertex", "fan_pixel" );

	if ( !drawer.pipeline.value ) {

		drawer.problem = stock::text ( "the fan pipeline could not be made" );

		return false;

	}

	return true;

}

void graphics::fans_end ( fan_drawer& drawer ) {

	for ( const fan_page_set& each : drawer.pages )
		gpu::bind_set_destroy ( drawer.on, each.set );

	stencils_end ( drawer.gate, drawer.on );
	gpu::pipeline_destroy ( drawer.on, drawer.pipeline );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.pixel );

	for ( int32_t i = 0; i < 4; i++ )
		gpu::bind_layout_destroy ( drawer.on, drawer.layouts [ i ] );

	gpu::sampler_destroy ( drawer.on, drawer.filter );
	instances_drop ( drawer.on, drawer.memory );
	drawer = fan_drawer ( );

}

void graphics::fans_clear ( fan_drawer& drawer ) {

	drawer.vertices.clear ( );

}

void graphics::fans_triangle ( fan_drawer& drawer, const float* a, const float* b, const float* c, const float* uv_a, const float* uv_b, const float* uv_c, const float* tint ) {

	const float* points [ 3 ] = { a, b, c };
	const float* uvs [ 3 ] = { uv_a, uv_b, uv_c };

	for ( int32_t i = 0; i < 3; i++ ) {

		fan_vertex made;

		made.position [ 0 ] = points [ i ] [ 0 ];
		made.position [ 1 ] = points [ i ] [ 1 ];
		made.uv [ 0 ] = uvs [ i ] [ 0 ];
		made.uv [ 1 ] = uvs [ i ] [ 1 ];

		for ( int32_t k = 0; k < 4; k++ )
			made.tint [ k ] = static_cast < uint8_t > ( stock::clamp ( tint [ k ], 0.0f, 1.0f ) * 255.0f + 0.5f );

		drawer.vertices.push ( made );

	}

}

gpu::bind_set graphics::fans_page_set ( fan_drawer& drawer, gpu::texture page ) {

	for ( const fan_page_set& each : drawer.pages )
		if ( each.page.value == page.value )
			return each.set;

	gpu::bind_item items [ 2 ];
	fan_page_set made;

	items [ 0 ].slot = drawer.page_binding;
	items [ 0 ].picture = gpu::texture_view ( drawer.on, page );
	items [ 1 ].slot = drawer.filter_binding;
	items [ 1 ].filter = drawer.filter;
	made.page = page;
	made.set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 2 ], items, 2 );

	if ( made.set.value )
		drawer.pages.push ( made );

	return made.set;

}

void graphics::fans_forget ( fan_drawer& drawer, gpu::texture page ) {

	for ( int32_t i = 0; i < drawer.pages.count ( ); i++ ) {

		if ( drawer.pages [ i ].page.value != page.value )
			continue;

		gpu::bind_set_destroy ( drawer.on, drawer.pages [ i ].set );
		drawer.pages.remove ( i );

		return;

	}

}

bool graphics::fans_prepare ( fan_drawer& drawer ) {

	int32_t count = drawer.vertices.count ( );

	if ( count == 0 )
		return true;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.memory, static_cast < int64_t > ( count ) * FAN_VERTEX_BYTES, offset );

	if ( !into )
		return false;

	drawer.offset = offset;

	for ( int32_t i = 0; i < count; i++ )
		stock::bytes_copy ( into + static_cast < int64_t > ( i ) * FAN_VERTEX_BYTES, &drawer.vertices [ i ], FAN_VERTEX_BYTES );

	return true;

}

bool graphics::fans_draw_span ( fan_drawer& drawer, gpu::commands list, const float* camera, gpu::texture page, int32_t first, int32_t count, const stencil_cut* cut ) {

	if ( count <= 0 )
		return true;

	float constants [ FAN_DRAW_DATA / 4 ] = { };
	gpu::bind_set set = fans_page_set ( drawer, page );
	bool through = cut && stencils_use ( drawer.gate, drawer.on, list, *cut, drawer.problem );

	stock::bytes_copy ( constants, camera, 64 );

	if ( through )
		stock::bytes_copy ( constants + 16, cut->knobs, sizeof ( cut->knobs ) );

	return set.value && ( through || gpu::pipeline_set ( list, drawer.pipeline ) ) && gpu::draw_data ( list, constants, FAN_DRAW_DATA ) && gpu::vertices_set ( list, 0, drawer.memory.buffer, drawer.offset ) && gpu::bind_set_use ( list, 2, set ) && gpu::draw ( list, count, 1, first, 0 );

}