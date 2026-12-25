#include "graphics/vision/vision.h"
#include "graphics/encoding/encoding.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "gpu/formats/formats.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

constinit const char* const graphics::vision_shader_source =
	"struct vision_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 uv;\n"
	"}\n"
	"\n"
	"[draw] uniform vision_knobs {\n"
	"\tfloat4 red;\n"
	"\tfloat4 green;\n"
	"\tfloat4 blue;\n"
	"}\n"
	"\n"
	"[material] texture2d vision_picture;\n"
	"[material] sampler vision_filter;\n"
	"\n"
	"vertex vision_to_pixel vision_vertex ( uint corner : vertex_index ) {\n"
	"\tvision_to_pixel out;\n"
	"\tfloat2 at = float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) );\n"
	"\tout.position = float4 ( at.x * 2.0 - 1.0, at.y * 2.0 - 1.0, 0, 1 );\n"
	"\tout.uv = float2 ( at.x, 1.0 - at.y );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float3 vision_linear ( float3 c ) {\n"
	"\tfloat3 low = c / 12.92;\n"
	"\tfloat3 high = pow ( ( c + float3 ( 0.055 ) ) / 1.055, float3 ( 2.4 ) );\n"
	"\treturn lerp ( high, low, step ( c, float3 ( 0.04045 ) ) );\n"
	"}\n"
	"\n"
	"float3 vision_stored ( float3 c ) {\n"
	"\tfloat3 low = c * 12.92;\n"
	"\tfloat3 high = pow ( c, float3 ( 1.0 / 2.4 ) ) * 1.055 - float3 ( 0.055 );\n"
	"\treturn lerp ( high, low, step ( c, float3 ( 0.0031308 ) ) );\n"
	"}\n"
	"\n"
	"pixel float4 vision_pixel ( vision_to_pixel from ) {\n"
	"\tfloat4 shown = sample ( vision_picture, vision_filter, from.uv );\n"
	"\tif ( vision_knobs.red.w < 0.5 ) {\n"
	"\t\treturn shown;\n"
	"\t}\n"
	"\tfloat3 light = shown.rgb;\n"
	"\tif ( vision_knobs.green.w > 0.5 ) {\n"
	"\t\tlight = vision_linear ( light );\n"
	"\t}\n"
	"\tfloat3 turned = clamp ( float3 ( dot ( light, vision_knobs.red.xyz ), dot ( light, vision_knobs.green.xyz ), dot ( light, vision_knobs.blue.xyz ) ), float3 ( 0.0 ), float3 ( 1.0 ) );\n"
	"\tif ( vision_knobs.green.w > 0.5 ) {\n"
	"\t\tturned = vision_stored ( turned );\n"
	"\t}\n"
	"\treturn float4 ( turned, shown.a );\n"
	"}";

bool graphics::vision_wanted ( const vision_filter& filter ) {

	return filter.kind != vision_kind::FULL && filter.strength > 0.0f;

}

void graphics::vision_matrix ( const vision_filter& filter, float* out ) {

	const float seen [ VISION_KINDS ] [ 9 ] = {
		{ 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f },
		{ 0.152286f, 1.052583f, -0.204868f, 0.114503f, 0.786281f, 0.099216f, -0.003882f, -0.048116f, 1.051998f },
		{ 0.367322f, 0.860646f, -0.227968f, 0.280085f, 0.672501f, 0.047413f, -0.011820f, 0.042940f, 0.968881f },
		{ 1.255528f, -0.076749f, -0.178779f, -0.078411f, 0.930809f, 0.147602f, 0.004733f, 0.691367f, 0.303900f }
	};
	const float shifts [ 2 ] [ 9 ] = {
		{ 0.0f, 0.0f, 0.0f, VISION_SHIFT, 1.0f, 0.0f, VISION_SHIFT, 0.0f, 1.0f },
		{ 1.0f, 0.0f, VISION_SHIFT, 0.0f, 1.0f, VISION_SHIFT, 0.0f, 0.0f, 0.0f }
	};
	int32_t kind = stock::clamp ( static_cast < int32_t > ( filter.kind ), 0, VISION_KINDS - 1 );
	float strength = stock::clamp ( filter.strength, 0.0f, 1.0f );
	const float* shift = shifts [ filter.kind == vision_kind::BLUE_WEAK ? 1 : 0 ];
	float lost [ 9 ] = { };

	for ( int32_t i = 0; i < 9; i++ )
		lost [ i ] = seen [ 0 ] [ i ] - seen [ kind ] [ i ];

	for ( int32_t row = 0; row < 3; row++ ) {

		for ( int32_t column = 0; column < 3; column++ ) {

			int32_t at = row * 3 + column;
			float change = -lost [ at ];

			if ( !filter.seen ) {

				change = 0.0f;

				for ( int32_t k = 0; k < 3; k++ )
					change += shift [ row * 3 + k ] * lost [ k * 3 + column ];

			}

			out [ at ] = seen [ 0 ] [ at ] + change * strength;

		}

	}

}

void graphics::vision_apply ( const vision_filter& filter, const float* stored, float* out ) {

	float matrix [ 9 ] = { };
	float light [ 3 ] = { };

	vision_matrix ( filter, matrix );

	for ( int32_t c = 0; c < 3; c++ )
		light [ c ] = encoding_linear ( stored [ c ] );

	for ( int32_t c = 0; c < 3; c++ ) {

		float turned = stock::clamp ( matrix [ c * 3 ] * light [ 0 ] + matrix [ c * 3 + 1 ] * light [ 1 ] + matrix [ c * 3 + 2 ] * light [ 2 ], 0.0f, 1.0f );

		out [ c ] = turned <= 0.0031308f ? turned * 12.92f : stock::pow ( turned, 1.0f / 2.4f ) * 1.055f - 0.055f;

	}

}

bool graphics::vision_start ( vision_drawer& drawer, gpu::device on, gpu::format target ) {

	vision_stop ( drawer );
	drawer.on = on;
	drawer.target = target;
	drawer.tried = true;

	shade::result vertex_code;
	shade::result pixel_code;

	if ( !shaders_compile ( vision_shader_source, "vision_vertex", vertex_code, drawer.problem ) || !shaders_compile ( vision_shader_source, "vision_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::sampler_desc filter;
	gpu::pipeline_desc desc;

	drawer.vertex = shaders_make ( on, vertex_code );
	drawer.pixel = shaders_make ( on, pixel_code );
	drawer.picture_binding = shaders_binding ( pixel_code.reflect, "vision_picture" );
	drawer.filter_binding = shaders_binding ( pixel_code.reflect, "vision_filter" );
	filter.larger = gpu::filter::NEAREST;
	filter.smaller = gpu::filter::NEAREST;
	filter.between_mips = gpu::filter::NEAREST;
	filter.u = gpu::address::CLAMP;
	filter.v = gpu::address::CLAMP;
	filter.name = "color vision";
	drawer.filter = gpu::sampler_make ( on, filter );

	if ( !shaders_layouts ( on, stages, 2, drawer.layouts ) || !drawer.vertex.value || !drawer.pixel.value || !drawer.filter.value ) {

		drawer.problem = stock::text ( "the color vision shaders, layouts or sampler could not be made" );

		return false;

	}

	desc.vertex = drawer.vertex;
	desc.pixel = drawer.pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = drawer.layouts [ i ];

	desc.draw_data_size = VISION_KNOB_BYTES;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = target;
	desc.color_count = 1;
	desc.name = "color vision";
	drawer.pipeline = gpu::pipeline_make ( on, desc );

	if ( !drawer.pipeline.value )
		drawer.problem = stock::text ( "the color vision pipeline could not be made" );

	return drawer.pipeline.value != 0;

}

bool graphics::vision_ready ( vision_drawer& drawer, gpu::device on, gpu::format target, int32_t width, int32_t height ) {

	if ( width <= 0 || height <= 0 )
		return false;

	if ( !drawer.tried )
		vision_start ( drawer, on, target );

	if ( !drawer.pipeline.value )
		return false;

	if ( drawer.picture.value && drawer.width == width && drawer.height == height )
		return true;

	gpu::texture_desc desc;
	gpu::bind_item items [ 2 ];

	gpu::bind_set_destroy ( on, drawer.set );
	gpu::texture_destroy ( on, drawer.picture );
	drawer.set = gpu::bind_set ( );
	desc.pixels = target;
	desc.width = width;
	desc.height = height;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "before color vision";
	drawer.picture = gpu::texture_make ( on, desc );
	drawer.width = width;
	drawer.height = height;

	if ( !drawer.picture.value )
		return false;

	items [ 0 ].slot = drawer.picture_binding;
	items [ 0 ].picture = gpu::texture_view ( on, drawer.picture );
	items [ 1 ].slot = drawer.filter_binding;
	items [ 1 ].filter = drawer.filter;
	drawer.set = gpu::bind_set_make ( on, drawer.layouts [ 2 ], items, 2 );

	return drawer.set.value != 0;

}

void graphics::vision_stop ( vision_drawer& drawer ) {

	if ( drawer.tried ) {

		gpu::bind_set_destroy ( drawer.on, drawer.set );
		gpu::texture_destroy ( drawer.on, drawer.picture );
		gpu::pipeline_destroy ( drawer.on, drawer.pipeline );
		gpu::shader_destroy ( drawer.on, drawer.vertex );
		gpu::shader_destroy ( drawer.on, drawer.pixel );

		for ( int32_t i = 0; i < 4; i++ )
			gpu::bind_layout_destroy ( drawer.on, drawer.layouts [ i ] );

		gpu::sampler_destroy ( drawer.on, drawer.filter );

	}

	drawer = vision_drawer ( );

}

bool graphics::vision_draw ( vision_drawer& drawer, gpu::commands list, gpu::texture into, const vision_box* boxes, int32_t count ) {

	if ( !drawer.set.value || !into.value )
		return false;

	gpu::pass_desc pass;
	float knobs [ 12 ] = { };

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, into );
	pass.colors [ 0 ].load = gpu::load_choice::CLEAR;
	pass.color_count = 1;
	pass.width = drawer.width;
	pass.height = drawer.height;
	pass.name = "color vision";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( drawer.width ), static_cast < float > ( drawer.height ) );
	gpu::scissor_set ( list, 0, 0, drawer.width, drawer.height );

	bool fine = gpu::pipeline_set ( list, drawer.pipeline ) && gpu::draw_data ( list, knobs, VISION_KNOB_BYTES ) && gpu::bind_set_use ( list, 2, drawer.set ) && gpu::draw ( list, 3 );
	bool curved = gpu::format_about ( drawer.target ).number != gpu::format_number::SRGB;

	for ( int32_t i = 0; fine && i < count; i++ ) {

		const vision_box& one = boxes [ i ];
		int32_t left = stock::clamp ( one.place [ 0 ], 0, drawer.width );
		int32_t top = stock::clamp ( one.place [ 1 ], 0, drawer.height );
		int32_t right = stock::clamp ( one.place [ 0 ] + one.place [ 2 ], left, drawer.width );
		int32_t bottom = stock::clamp ( one.place [ 1 ] + one.place [ 3 ], top, drawer.height );
		float matrix [ 9 ] = { };

		if ( right <= left || bottom <= top || !vision_wanted ( one.filter ) )
			continue;

		vision_matrix ( one.filter, matrix );

		for ( int32_t c = 0; c < 9; c++ )
			knobs [ c / 3 * 4 + c % 3 ] = matrix [ c ];

		knobs [ 3 ] = 1.0f;
		knobs [ 7 ] = curved ? 1.0f : 0.0f;
		gpu::scissor_set ( list, left, top, right - left, bottom - top );
		fine = gpu::draw_data ( list, knobs, VISION_KNOB_BYTES ) && gpu::draw ( list, 3 );

	}

	gpu::pass_end ( list );
	drawer.passes++;

	return fine;

}