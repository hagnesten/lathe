#include "graphics/softening/softening.h"
#include "graphics/creases/creases.h"
#include "graphics/meshes/meshes.h"
#include "graphics/post/post.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::softening_shader_source =
	"float softening_share ( float2 uv ) {\n"
	"\tfloat2 size = post_knobs.f.xy;\n"
	"\tfloat depth = load ( post_glow, clamp ( int2 ( uv * size ), int2 ( 0, 0 ), int2 ( size ) - 1 ), 0 ).r;\n"
	"\tfloat deep = min ( ( post_knobs.c.x * depth + post_knobs.c.y ) / max ( post_knobs.c.z * depth + post_knobs.c.w, 0.000001 ), 1000000.0 );\n"
	"\tfloat2 aside = ( uv * float2 ( 2.0, -2.0 ) + float2 ( -1.0, 1.0 ) - post_knobs.e.zw ) * post_knobs.e.xy;\n"
	"\tfloat stretch = sqrt ( 1.0 + dot ( aside, aside ) );\n"
	"\tfloat climb = dot ( float3 ( aside, 1.0 ), post_knobs.d.xyz ) / stretch;\n"
	"\treturn post_knobs.b.y * fog_share ( climb, deep * stretch, post_knobs.b.z, post_knobs.a, post_knobs.b.x );\n"
	"}\n"
	"\n"
	"float4 softening_lit ( float2 uv ) {\n"
	"\tfloat share = softening_share ( uv );\n"
	"\treturn float4 ( sample ( post_source, post_filter, uv ).rgb * share, share );\n"
	"}\n"
	"\n"
	"pixel float4 softening_gather ( post_to_pixel from ) {\n"
	"\tfloat2 t = post_knobs.g.xy * 0.5;\n"
	"\treturn ( softening_lit ( from.uv + float2 ( -t.x, -t.y ) ) + softening_lit ( from.uv + float2 ( t.x, -t.y ) ) + softening_lit ( from.uv + float2 ( -t.x, t.y ) ) + softening_lit ( from.uv + t ) ) * 0.25;\n"
	"}\n"
	"\n"
	"pixel float4 softening_down ( post_to_pixel from ) {\n"
	"\tfloat2 t = post_knobs.g.xy;\n"
	"\treturn ( sample ( post_source, post_filter, from.uv + float2 ( -t.x, -t.y ) ) + sample ( post_source, post_filter, from.uv + float2 ( t.x, -t.y ) ) + sample ( post_source, post_filter, from.uv + float2 ( -t.x, t.y ) ) + sample ( post_source, post_filter, from.uv + t ) ) * 0.25;\n"
	"}\n"
	"\n"
	"float4 softening_tent ( float2 uv, float2 t ) {\n"
	"\tfloat4 sum = sample ( post_source, post_filter, uv ) * 4.0;\n"
	"\tsum += ( sample ( post_source, post_filter, uv + float2 ( t.x, 0 ) ) + sample ( post_source, post_filter, uv + float2 ( -t.x, 0 ) ) + sample ( post_source, post_filter, uv + float2 ( 0, t.y ) ) + sample ( post_source, post_filter, uv + float2 ( 0, -t.y ) ) ) * 2.0;\n"
	"\tsum += sample ( post_source, post_filter, uv + t ) + sample ( post_source, post_filter, uv - t ) + sample ( post_source, post_filter, uv + float2 ( t.x, -t.y ) ) + sample ( post_source, post_filter, uv + float2 ( -t.x, t.y ) );\n"
	"\treturn sum / 16.0;\n"
	"}\n"
	"\n"
	"pixel float4 softening_up ( post_to_pixel from ) {\n"
	"\treturn softening_tent ( from.uv, post_knobs.g.xy ) * post_knobs.g.z;\n"
	"}\n"
	"\n"
	"pixel float4 softening_lay ( post_to_pixel from ) {\n"
	"\tfloat4 around = softening_tent ( from.uv, post_knobs.g.xy );\n"
	"\treturn float4 ( around.rgb / max ( around.a, 0.000001 ), softening_share ( from.uv ) );\n"
	"}\n"
	"\n";

bool graphics::softening_begin ( post_drawer& drawer, const char* source ) {

	const char* names [ POST_SOFTENING_PASSES ] = { "softening_gather", "softening_down", "softening_up", "softening_lay" };
	gpu::blend_desc blends [ POST_SOFTENING_PASSES ];

	blends [ SOFTENING_UP ].on = true;
	blends [ SOFTENING_UP ].color_from = blends [ SOFTENING_UP ].alpha_from = gpu::blend_factor::ONE;
	blends [ SOFTENING_UP ].color_to = blends [ SOFTENING_UP ].alpha_to = gpu::blend_factor::ONE;
	blends [ SOFTENING_LAY ] = gpu::blend_alpha ( );
	blends [ SOFTENING_LAY ].alpha_from = gpu::blend_factor::ZERO;
	blends [ SOFTENING_LAY ].alpha_to = gpu::blend_factor::ONE;

	for ( int32_t i = 0; i < POST_SOFTENING_PASSES; i++ ) {

		shade::result code;

		if ( !shaders_compile ( source, names [ i ], code, drawer.problem ) )
			return false;

		drawer.softening_shaders [ i ] = shaders_make ( drawer.on, code );
		drawer.softening_pipelines [ i ] = post_pipeline ( drawer, drawer.softening_shaders [ i ], drawer.light, blends [ i ], names [ i ] );

		if ( drawer.softening_pipelines [ i ].value )
			continue;

		drawer.problem = stock::text ( "the pipelines that soften what is in fog could not be made" );

		return false;

	}

	return true;

}

void graphics::softening_end ( post_drawer& drawer ) {

	for ( int32_t i = 0; i < POST_SOFTENING_PASSES; i++ ) {

		gpu::pipeline_destroy ( drawer.on, drawer.softening_pipelines [ i ] );
		gpu::shader_destroy ( drawer.on, drawer.softening_shaders [ i ] );

	}

}

void graphics::softening_knobs ( const mesh_light& light, const float* view_projection, const float* eye, const crease_picture& surfaces, float* out ) {

	float fog [ FOGS_HEAD_ROWS * 4 ];
	crease_lens lens;

	fogs_head ( light, fog );
	creases_lens ( view_projection, eye, lens );
	out [ 4 ] = light.fog.most;
	out [ 5 ] = light.fog.haze;
	out [ 6 ] = eye [ 1 ];
	out [ 12 ] = lens.right [ 1 ];
	out [ 13 ] = lens.up [ 1 ];
	out [ 14 ] = lens.ahead [ 1 ];
	out [ 16 ] = lens.right [ 3 ];
	out [ 17 ] = lens.up [ 3 ];
	out [ 18 ] = lens.middle [ 0 ];
	out [ 19 ] = lens.middle [ 1 ];
	out [ 20 ] = static_cast < float > ( surfaces.width );
	out [ 21 ] = static_cast < float > ( surfaces.height );

	for ( int32_t i = 0; i < 4; i++ ) {

		out [ i ] = fog [ i ];
		out [ 8 + i ] = lens.deep_by [ i ];

	}

}

bool graphics::softening_draw ( post_drawer& drawer, gpu::commands list, const mesh_light& light, const float* view_projection, const float* eye, const crease_picture& surfaces, gpu::texture picture, int32_t width, int32_t height, post_chain& chain ) {

	tools::mark_scope marked ( "soft in fog", tools::mark_group::PASS );
	float knobs [ POST_KNOBS ] = { };

	if ( !post_chain_make ( drawer, chain, width, height ) )
		return false;

	const gpu::texture lit [ POST_PICTURES ] = { picture, surfaces.deep };

	softening_knobs ( light, view_projection, eye, surfaces, knobs );
	knobs [ 24 ] = 1.0f / static_cast < float > ( width );
	knobs [ 25 ] = 1.0f / static_cast < float > ( height );
	knobs [ 26 ] = light.fog.haze_spread / ( 1.0f - light.fog.haze_spread );

	bool fine = post_pass ( drawer, list, drawer.softening_pipelines [ SOFTENING_GATHER ], chain.levels [ 0 ], chain.widths [ 0 ], chain.heights [ 0 ], false, lit, knobs, "soft in fog" );

	for ( int32_t i = 1; fine && i < chain.count; i++ ) {

		const gpu::texture finer [ POST_PICTURES ] = { chain.levels [ i - 1 ] };

		knobs [ 24 ] = 1.0f / static_cast < float > ( chain.widths [ i - 1 ] );
		knobs [ 25 ] = 1.0f / static_cast < float > ( chain.heights [ i - 1 ] );
		fine = post_pass ( drawer, list, drawer.softening_pipelines [ SOFTENING_DOWN ], chain.levels [ i ], chain.widths [ i ], chain.heights [ i ], false, finer, knobs, "soft in fog" );

	}

	for ( int32_t i = chain.count - 1; fine && i >= 0; i-- ) {

		const gpu::texture coarser [ POST_PICTURES ] = { chain.levels [ i ], surfaces.deep };

		knobs [ 24 ] = 1.0f / static_cast < float > ( chain.widths [ i ] );
		knobs [ 25 ] = 1.0f / static_cast < float > ( chain.heights [ i ] );
		fine = i > 0 ? post_pass ( drawer, list, drawer.softening_pipelines [ SOFTENING_UP ], chain.levels [ i - 1 ], chain.widths [ i - 1 ], chain.heights [ i - 1 ], true, coarser, knobs, "soft in fog" ) : post_pass ( drawer, list, drawer.softening_pipelines [ SOFTENING_LAY ], picture, width, height, true, coarser, knobs, "soft in fog" );

	}

	return fine;

}