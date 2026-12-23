#include "graphics/nights/nights.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"

constinit const char* const graphics::nights_source =
	"[draw] uniform night {\n"
	"\tfloat4 across;\n"
	"\tfloat4 upward;\n"
	"\tfloat4 ahead;\n"
	"\tfloat4 sun;\n"
	"\tfloat4 moon;\n"
	"\tfloat4 pole;\n"
	"\tfloat4 spring;\n"
	"\tfloat4 light;\n"
	"}\n"
	"\n"
	"struct night_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 at;\n"
	"}\n"
	"\n"
	"vertex night_to_pixel night_vertex ( uint corner : vertex_index ) {\n"
	"\tnight_to_pixel out;\n"
	"\tfloat2 at = float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) ) * 2.0 - 1.0;\n"
	"\tout.position = float4 ( at.x, at.y, 0, 1 );\n"
	"\tout.at = at;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float night_chance ( uint seed ) {\n"
	"\tuint mixed = ( seed ^ ( seed >> 15u ) ) * 2654435761u;\n"
	"\tmixed = ( mixed ^ ( mixed >> 13u ) ) * 1274126177u;\n"
	"\treturn float ( ( mixed ^ ( mixed >> 16u ) ) >> 8u ) / 16777216.0;\n"
	"}\n"
	"\n"
	"float3 night_layer ( float3 at, float wide, int layer ) {\n"
	"\tfloat3 size = abs ( at );\n"
	"\tint side = size.x >= size.y && size.x >= size.z ? 0 : size.y >= size.z ? 1 : 2;\n"
	"\tfloat far = side == 0 ? at.x : side == 1 ? at.y : at.z;\n"
	"\tfloat2 flat = ( side == 0 ? at.yz : side == 1 ? at.zx : at.xy ) / abs ( far );\n"
	"\tfloat2 cell = clamp ( floor ( ( flat * 0.5 + 0.5 ) * 34.0 ), float2 ( 0.0 ), float2 ( 33.0 ) );\n"
	"\tuint seed = ( uint ( layer * 6 + side * 2 + ( far > 0.0 ? 1 : 0 ) ) * 1156u + uint ( cell.y ) * 34u + uint ( cell.x ) ) * 5u + 1u;\n"
	"\tif ( night_chance ( seed + 4u ) > 0.66 )\n"
	"\t\treturn float3 ( 0.0 );\n"
	"\tfloat2 spot = ( cell + 0.12 + 0.76 * float2 ( night_chance ( seed ), night_chance ( seed + 1u ) ) ) / 17.0 - 1.0;\n"
	"\tfloat3 star = side == 0 ? float3 ( 1.0, spot.x, spot.y ) : side == 1 ? float3 ( spot.y, 1.0, spot.x ) : float3 ( spot.x, spot.y, 1.0 );\n"
	"\tif ( far < 0.0 )\n"
	"\t\tstar = side == 0 ? float3 ( -1.0, spot.x, spot.y ) : side == 1 ? float3 ( spot.y, -1.0, spot.x ) : float3 ( spot.x, spot.y, -1.0 );\n"
	"\tfloat away = length ( cross ( at, normalize ( star ) ) );\n"
	"\tfloat bright = min ( 0.03 * pow ( max ( night_chance ( seed + 2u ), 0.00005 ), -0.8 ), 12.0 );\n"
	"\tfloat warm = night_chance ( seed + 3u );\n"
	"\tfloat3 tint = lerp ( float3 ( 0.72, 0.82, 1.0 ), float3 ( 1.0, 0.82, 0.62 ), warm * warm );\n"
	"\tfloat round = away / wide;\n"
	"\treturn tint * ( bright * exp ( -round * round ) );\n"
	"}\n"
	"\n"
	"float3 night_stars ( float3 look, float wide ) {\n"
	"\tfloat3 at = float3 ( dot ( look, night.spring.xyz ), dot ( look, cross ( night.pole.xyz, night.spring.xyz ) ), dot ( look, night.pole.xyz ) );\n"
	"\tfloat3 sum = float3 ( 0.0 );\n"
	"\tfor ( int i = 0; i < 3; i++ ) {\n"
	"\t\tsum += night_layer ( at, wide, i );\n"
	"\t\tat = float3 ( at.y * 0.8 + at.z * 0.6, at.z * 0.8 - at.y * 0.6, at.x );\n"
	"\t}\n"
	"\treturn sum;\n"
	"}\n"
	"\n"
	"pixel float4 night_pixel ( night_to_pixel from ) {\n"
	"\tfloat3 look = normalize ( night.across.xyz * from.at.x + night.upward.xyz * from.at.y + night.ahead.xyz );\n"
	"\tfloat3 light = night.across.w > 0.0 ? night_stars ( look, max ( night.upward.w, 0.00107 ) ) * night.across.w : float3 ( 0.0 );\n"
	"\tfloat facing = dot ( look, night.moon.xyz );\n"
	"\tfloat half = night.ahead.w;\n"
	"\tif ( half > 0.0 && facing > 0.9 ) {\n"
	"\t\tfloat3 beside = look - night.moon.xyz * facing;\n"
	"\t\tfloat away = length ( beside ) / half;\n"
	"\t\tfloat inside = 1.0 - smoothstep ( 1.0 - night.upward.w / half, 1.0 + night.upward.w / half, away );\n"
	"\t\tfloat3 out = beside / half - night.moon.xyz * sqrt ( max ( 1.0 - away * away, 0.0 ) );\n"
	"\t\tfloat lit = smoothstep ( -0.02, 0.25, dot ( out, night.sun.xyz ) );\n"
	"\t\tfloat3 right = normalize ( cross ( night.pole.xyz, night.moon.xyz ) );\n"
	"\t\tfloat2 face = float2 ( dot ( out, right ), dot ( out, cross ( night.moon.xyz, right ) ) );\n"
	"\t\tfloat dark = max ( 1.0 - length ( ( face - float2 ( -0.3, 0.42 ) ) * float2 ( 1.0, 1.2 ) ) * 2.6, 0.0 ) + max ( 1.0 - length ( face - float2 ( 0.28, 0.3 ) ) * 3.2, 0.0 );\n"
	"\t\tdark += max ( 1.0 - length ( ( face - float2 ( -0.55, 0.0 ) ) * float2 ( 1.4, 0.9 ) ) * 2.0, 0.0 ) + max ( 1.0 - length ( face - float2 ( 0.5, 0.02 ) ) * 3.4, 0.0 ) + max ( 1.0 - length ( face - float2 ( -0.18, -0.36 ) ) * 3.6, 0.0 );\n"
	"\t\tlight = lerp ( light, night.light.rgb * ( lit * ( 1.0 - 0.5 * smoothstep ( 0.0, 0.5, dark ) ) ), inside );\n"
	"\t}\n"
	"\tfloat rise = max ( look.y, 0.0 );\n"
	"\tfloat air = 1.0 / ( rise + 0.15 * pow ( rise * 57.29578 + 3.885, -1.253 ) );\n"
	"\treturn float4 ( light * exp ( float3 ( -0.0661, -0.1468, -0.2762 ) * air ) * smoothstep ( -0.002, 0.002, look.y ), 0 );\n"
	"}";

bool graphics::nights_begin ( night_painter& painter, gpu::device on, gpu::format color, gpu::format depth, stock::text& problem ) {

	shade::result vertex;
	shade::result pixel;

	painter = night_painter ( );
	painter.on = on;

	if ( !shaders_compile ( nights_source, "night_vertex", vertex, problem ) || !shaders_compile ( nights_source, "night_pixel", pixel, problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex.reflect, &pixel.reflect };
	gpu::pipeline_desc desc;

	painter.vertex = shaders_make ( on, vertex );
	painter.pixel = shaders_make ( on, pixel );

	if ( !painter.vertex.value || !painter.pixel.value || !shaders_layouts ( on, stages, 2, painter.layouts ) ) {

		problem = stock::text ( "the shaders that draw the stars could not be made" );

		return false;

	}

	desc.vertex = painter.vertex;
	desc.pixel = painter.pixel;
	desc.draw_data_size = NIGHTS_KNOBS * 4;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = color;
	desc.color_count = 1;
	desc.blends [ 0 ].on = true;
	desc.blends [ 0 ].color_to = gpu::blend_factor::ONE;
	desc.blends [ 0 ].alpha_to = gpu::blend_factor::ONE;
	desc.depth = depth;
	desc.depth_test = false;
	desc.depth_write = false;
	desc.name = "stars";
	painter.pipeline.desc = desc;

	return true;

}

void graphics::nights_end ( night_painter& painter ) {

	sampling_drop ( painter.on, painter.pipeline );
	gpu::shader_destroy ( painter.on, painter.vertex );
	gpu::shader_destroy ( painter.on, painter.pixel );

	for ( gpu::bind_layout one : painter.layouts )
		gpu::bind_layout_destroy ( painter.on, one );

	painter = night_painter ( );

}

bool graphics::nights_draw ( night_painter& painter, gpu::commands list, const night_look& look, const float* sky, float pixels_high, int32_t samples ) {

	float knobs [ NIGHTS_KNOBS ] = { };
	stock::vector3 upward = { sky [ 4 ], sky [ 5 ], sky [ 6 ] };
	stock::vector3 ahead = { sky [ 8 ], sky [ 9 ], sky [ 10 ] };

	stock::bytes_copy ( knobs, sky, 12 );
	stock::bytes_copy ( knobs + 4, sky + 4, 12 );
	stock::bytes_copy ( knobs + 8, sky + 8, 12 );
	stock::bytes_copy ( knobs + 12, look.sun, 12 );
	stock::bytes_copy ( knobs + 16, look.moon, 12 );
	stock::bytes_copy ( knobs + 20, look.pole, 12 );
	stock::bytes_copy ( knobs + 24, look.spring, 12 );
	stock::bytes_copy ( knobs + 28, look.moon_light, 12 );
	knobs [ 7 ] = 2.0f * stock::length ( upward ) / ( stock::max ( stock::length ( ahead ), 1.0e-6f ) * stock::max ( pixels_high, 1.0f ) );

	float share = NIGHTS_STAR_WIDE / stock::max ( knobs [ 7 ], NIGHTS_STAR_WIDE );

	knobs [ 3 ] = look.stars * share * share;
	knobs [ 11 ] = stock::sin ( look.moon_size * 0.5f * stock::pi_float / 180.0f );

	return gpu::pipeline_set ( list, sampling_take ( painter.on, painter.pipeline, samples ) ) && gpu::draw_data ( list, knobs, NIGHTS_KNOBS * 4 ) && gpu::draw ( list, 3 );

}