#include "graphics/encoding/encoding.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"

constinit const char* const graphics::encoding_shader_source =
	"struct encoding_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 uv;\n"
	"}\n"
	"\n"
	"[draw] uniform encoding_knobs {\n"
	"\tfloat4 a;\n"
	"}\n"
	"\n"
	"[material] texture2d encoding_picture;\n"
	"[material] sampler encoding_filter;\n"
	"\n"
	"vertex encoding_to_pixel encoding_vertex ( uint corner : vertex_index ) {\n"
	"\tencoding_to_pixel out;\n"
	"\tfloat2 at = float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) );\n"
	"\tout.position = float4 ( at.x * 2.0 - 1.0, at.y * 2.0 - 1.0, 0, 1 );\n"
	"\tout.uv = float2 ( at.x, 1.0 - at.y );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float3 encoding_linear ( float3 c ) {\n"
	"\tfloat3 low = c / 12.92;\n"
	"\tfloat3 high = pow ( ( c + float3 ( 0.055 ) ) / 1.055, float3 ( 2.4 ) );\n"
	"\treturn lerp ( high, low, step ( c, float3 ( 0.04045 ) ) );\n"
	"}\n"
	"\n"
	"float3 encoding_pq ( float3 nits ) {\n"
	"\tfloat3 y = clamp ( nits / 10000.0, float3 ( 0.0 ), float3 ( 1.0 ) );\n"
	"\tfloat3 p = pow ( y, float3 ( 0.1593017578125 ) );\n"
	"\treturn pow ( ( float3 ( 0.8359375 ) + p * 18.8515625 ) / ( float3 ( 1.0 ) + p * 18.6875 ), float3 ( 78.84375 ) );\n"
	"}\n"
	"\n"
	"pixel float4 encoding_pixel ( encoding_to_pixel from ) {\n"
	"\tfloat4 seen = sample ( encoding_picture, encoding_filter, from.uv );\n"
	"\tfloat3 light = encoding_linear ( clamp ( seen.rgb, float3 ( 0.0 ), float3 ( 1.0 ) ) ) * encoding_knobs.a.x;\n"
	"\tif ( encoding_knobs.a.y > 0.5 ) {\n"
	"\t\tfloat3 wide = float3 ( dot ( light, float3 ( 0.6274040, 0.3292820, 0.0433136 ) ), dot ( light, float3 ( 0.0690970, 0.9195400, 0.0113612 ) ), dot ( light, float3 ( 0.0163916, 0.0880132, 0.8955950 ) ) );\n"
	"\t\treturn float4 ( encoding_pq ( wide ), 1.0 );\n"
	"\t}\n"
	"\treturn float4 ( light / 80.0, 1.0 );\n"
	"}";

bool graphics::encoding_begin ( encoding_drawer& drawer, gpu::device on, gpu::format target ) {

	drawer = encoding_drawer ( );
	drawer.on = on;
	drawer.target = target;

	shade::result vertex_code;
	shade::result pixel_code;

	if ( !shaders_compile ( encoding_shader_source, "encoding_vertex", vertex_code, drawer.problem ) || !shaders_compile ( encoding_shader_source, "encoding_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::sampler_desc filter;
	gpu::pipeline_desc desc;

	drawer.vertex = shaders_make ( on, vertex_code );
	drawer.pixel = shaders_make ( on, pixel_code );
	drawer.picture_binding = shaders_binding ( pixel_code.reflect, "encoding_picture" );
	drawer.filter_binding = shaders_binding ( pixel_code.reflect, "encoding_filter" );
	filter.larger = gpu::filter::NEAREST;
	filter.smaller = gpu::filter::NEAREST;
	filter.between_mips = gpu::filter::NEAREST;
	filter.u = gpu::address::CLAMP;
	filter.v = gpu::address::CLAMP;
	filter.name = "encoding";
	drawer.filter = gpu::sampler_make ( on, filter );

	if ( !shaders_layouts ( on, stages, 2, drawer.layouts ) || !drawer.vertex.value || !drawer.pixel.value || !drawer.filter.value ) {

		drawer.problem = stock::text ( "the encoding shaders, layouts or sampler could not be made" );

		return false;

	}

	desc.vertex = drawer.vertex;
	desc.pixel = drawer.pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = drawer.layouts [ i ];

	desc.draw_data_size = ENCODING_KNOB_BYTES;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = target;
	desc.color_count = 1;
	desc.name = "hdr encoding";
	drawer.pipeline = gpu::pipeline_make ( on, desc );

	if ( !drawer.pipeline.value ) {

		drawer.problem = stock::text ( "the encoding pipeline could not be made" );

		return false;

	}

	return true;

}

void graphics::encoding_end ( encoding_drawer& drawer ) {

	gpu::bind_set_destroy ( drawer.on, drawer.set );
	gpu::pipeline_destroy ( drawer.on, drawer.pipeline );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.pixel );

	for ( int32_t i = 0; i < 4; i++ )
		gpu::bind_layout_destroy ( drawer.on, drawer.layouts [ i ] );

	gpu::sampler_destroy ( drawer.on, drawer.filter );
	drawer = encoding_drawer ( );

}

bool graphics::encoding_draw ( encoding_drawer& drawer, gpu::commands list, gpu::texture picture, gpu::texture into, int32_t width, int32_t height, gpu::color_range range, float white ) {

	if ( !drawer.pipeline.value || !picture.value || !into.value || width <= 0 || height <= 0 )
		return false;

	if ( !drawer.set.value || drawer.bound != picture.value ) {

		gpu::bind_item items [ 2 ];

		gpu::bind_set_destroy ( drawer.on, drawer.set );
		items [ 0 ].slot = drawer.picture_binding;
		items [ 0 ].picture = gpu::texture_view ( drawer.on, picture );
		items [ 1 ].slot = drawer.filter_binding;
		items [ 1 ].filter = drawer.filter;
		drawer.set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 2 ], items, 2 );
		drawer.bound = drawer.set.value ? picture.value : 0u;

	}

	if ( !drawer.set.value )
		return false;

	float knobs [ 4 ] = { };
	gpu::pass_desc pass;

	encoding_knobs ( range, white, knobs );
	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, into );
	pass.colors [ 0 ].load = gpu::load_choice::CLEAR;
	pass.color_count = 1;
	pass.width = width;
	pass.height = height;
	pass.name = "hdr encoding";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( width ), static_cast < float > ( height ) );
	gpu::scissor_set ( list, 0, 0, width, height );

	bool fine = gpu::pipeline_set ( list, drawer.pipeline ) && gpu::draw_data ( list, knobs, ENCODING_KNOB_BYTES ) && gpu::bind_set_use ( list, 2, drawer.set ) && gpu::draw ( list, 3 );

	gpu::pass_end ( list );
	drawer.passes++;

	return fine;

}

void graphics::encoding_knobs ( gpu::color_range range, float white, float* out ) {

	out [ 0 ] = white > 0.0f ? white : ENCODING_WHITE_GUESS;
	out [ 1 ] = range == gpu::color_range::HDR10 ? 1.0f : 0.0f;
	out [ 2 ] = 0.0f;
	out [ 3 ] = 0.0f;

}

float graphics::encoding_linear ( float stored ) {

	float c = stock::clamp ( stored, 0.0f, 1.0f );

	return c <= 0.04045f ? c / 12.92f : stock::pow ( ( c + 0.055f ) / 1.055f, 2.4f );

}

float graphics::encoding_pq ( float nits ) {

	float y = stock::clamp ( nits / ENCODING_PQ_PEAK, 0.0f, 1.0f );
	float p = stock::pow ( y, 0.1593017578125f );

	return stock::pow ( ( 0.8359375f + p * 18.8515625f ) / ( 1.0f + p * 18.6875f ), 78.84375f );

}

void graphics::encoding_wide_gamut ( const float* rec709, float* rec2020 ) {

	rec2020 [ 0 ] = 0.6274040f * rec709 [ 0 ] + 0.3292820f * rec709 [ 1 ] + 0.0433136f * rec709 [ 2 ];
	rec2020 [ 1 ] = 0.0690970f * rec709 [ 0 ] + 0.9195400f * rec709 [ 1 ] + 0.0113612f * rec709 [ 2 ];
	rec2020 [ 2 ] = 0.0163916f * rec709 [ 0 ] + 0.0880132f * rec709 [ 1 ] + 0.8955950f * rec709 [ 2 ];

}

void graphics::encoding_reference ( gpu::color_range range, float white, const float* stored, float* out ) {

	float knobs [ 4 ] = { };
	float light [ 3 ] = { };

	encoding_knobs ( range, white, knobs );

	for ( int32_t c = 0; c < 3; c++ )
		light [ c ] = encoding_linear ( stored [ c ] ) * knobs [ 0 ];

	if ( range == gpu::color_range::HDR10 ) {

		float wide [ 3 ] = { };

		encoding_wide_gamut ( light, wide );

		for ( int32_t c = 0; c < 3; c++ )
			out [ c ] = encoding_pq ( wide [ c ] );

	} else {

		for ( int32_t c = 0; c < 3; c++ )
			out [ c ] = light [ c ] / ENCODING_SCRGB_WHITE;

	}

	out [ 3 ] = 1.0f;

}