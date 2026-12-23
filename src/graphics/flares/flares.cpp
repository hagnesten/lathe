#include "graphics/flares/flares.h"
#include "gpu/drawing/drawing.h"
#include "graphics/shaders/shaders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"
#include "tools/profiler/marks/marks.h"

constinit const graphics::flare_ghost graphics::flares_ghosts [ FLARES_GHOSTS ] = {

	{ 0.45f, 0.05f, { 0.9f, 0.6f, 0.3f } },
	{ 0.72f, 0.025f, { 0.4f, 0.9f, 0.6f } },
	{ 1.3f, 0.08f, { 0.35f, 0.5f, 1.0f } },
	{ 1.62f, 0.13f, { 0.8f, 0.45f, 0.75f } },
	{ 2.1f, 0.06f, { 0.4f, 0.85f, 0.9f } },
	{ 2.45f, 0.2f, { 0.55f, 0.7f, 0.35f } },
	{ 0.2f, 0.035f, { 0.9f, 0.45f, 0.35f } },
	{ 2.9f, 0.1f, { 0.6f, 0.5f, 1.0f } }

};

constinit const char* const graphics::flares_shader_source =
	"struct flare_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 at;\n"
	"\tfloat share;\n"
	"}\n"
	"\n"
	"float flare_shown ( ) {\n"
	"\tif ( post_knobs.d.z <= 0.0 )\n"
	"\t\treturn 1.0;\n"
	"\tfloat open = 0.0;\n"
	"\tint2 last = int2 ( post_knobs.e.xy ) - 1;\n"
	"\tfor ( int i = 0; i < 16; i++ ) {\n"
	"\t\tfloat turn = float ( i ) * 2.39996323;\n"
	"\t\tfloat away = sqrt ( ( float ( i ) + 0.5 ) / 16.0 ) * post_knobs.d.w;\n"
	"\t\tfloat2 uv = post_knobs.d.xy + float2 ( cos ( turn ) * post_knobs.e.z, sin ( turn ) ) * away;\n"
	"\t\tfloat depth = load ( post_glow, clamp ( int2 ( floor ( uv * post_knobs.e.xy ) ), int2 ( 0, 0 ), last ), 0 ).r;\n"
	"\t\tfloat4 by = post_knobs.f;\n"
	"\t\topen += depth <= 0.0 || ( by.z * depth + by.w ) * post_knobs.d.z <= by.x * depth + by.y ? 0.0625 : 0.0;\n"
	"\t}\n"
	"\treturn open;\n"
	"}\n"
	"\n"
	"vertex flare_to_pixel flare_vertex ( uint corner : vertex_index ) {\n"
	"\tflare_to_pixel out;\n"
	"\tfloat2 at = float2 ( float ( corner & 1u ), float ( ( corner >> 1u ) & 1u ) ) * 2.0 - 1.0;\n"
	"\tfloat2 turned = float2 ( at.x * post_knobs.c.x - at.y * post_knobs.a.w / post_knobs.a.z * post_knobs.c.y, at.x * post_knobs.a.z / post_knobs.a.w * post_knobs.c.y + at.y * post_knobs.c.x );\n"
	"\tfloat2 uv = post_knobs.a.xy + turned * post_knobs.a.zw * float2 ( post_knobs.e.z, 1.0 );\n"
	"\tout.share = flare_shown ( );\n"
	"\tout.position = float4 ( uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0, 0, 1 );\n"
	"\tout.at = at;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float3 flare_disc ( float3 r ) {\n"
	"\treturn ( 1.0 - smoothstep ( float3 ( 0.86 ), float3 ( 0.96 ), r ) ) * ( 0.3 + 0.7 * r * r );\n"
	"}\n"
	"\n"
	"float3 flare_ring ( float3 r ) {\n"
	"\tfloat3 apart = ( r - 0.82 ) / 0.07;\n"
	"\treturn exp ( -apart * apart );\n"
	"}\n"
	"\n"
	"float3 flare_bright ( float2 uv ) {\n"
	"\tfloat2 away = abs ( uv - 0.5 ) * 2.0;\n"
	"\treturn sample_level ( post_dirt, post_filter, uv, 0.0 ).rgb * ( 1.0 - smoothstep ( 0.6, 1.0, max ( away.x, away.y ) ) );\n"
	"}\n"
	"\n"
	"float3 flare_screen ( float2 uv ) {\n"
	"\tfloat3 sum = float3 ( 0.0 );\n"
	"\tfloat2 out_from = 0.5 - uv;\n"
	"\tint count = int ( post_knobs.g.x );\n"
	"\tfor ( int i = 0; i < count; i++ ) {\n"
	"\t\tfloat scale = ( 0.35 + 0.33 * float ( i ) ) * post_knobs.g.y * ( ( i & 1 ) == 0 ? 1.0 : -0.7 );\n"
	"\t\tfloat2 apart = out_from * ( 0.06 * post_knobs.c.z );\n"
	"\t\tfloat2 at = 0.5 + out_from * scale;\n"
	"\t\tsum += float3 ( flare_bright ( at - apart ).r, flare_bright ( at ).g, flare_bright ( at + apart ).b ) / float ( i + 2 );\n"
	"\t}\n"
	"\tfloat2 along = out_from * float2 ( post_knobs.g.w, 1.0 );\n"
	"\tfloat2 step_to = along / max ( length ( along ), 0.001 ) * 0.42 / float2 ( post_knobs.g.w, 1.0 );\n"
	"\tfloat2 apart = step_to * ( 0.05 * post_knobs.c.z );\n"
	"\tsum += float3 ( flare_bright ( uv + step_to - apart ).r, flare_bright ( uv + step_to ).g, flare_bright ( uv + step_to + apart ).b ) * post_knobs.g.z;\n"
	"\treturn sum;\n"
	"}\n"
	"\n"
	"pixel float4 flare_pixel ( flare_to_pixel from ) {\n"
	"\tint kind = int ( post_knobs.b.w );\n"
	"\tif ( kind == 0 )\n"
	"\t\treturn load ( post_source, int2 ( from.position.xy ), 0 );\n"
	"\tfloat3 made = float3 ( 0.0 );\n"
	"\tfloat r = length ( from.at );\n"
	"\tfloat3 split = r * ( 1.0 + float3 ( 0.12, 0.0, -0.12 ) * post_knobs.c.z );\n"
	"\tfloat left = saturate ( 1.0 - r );\n"
	"\tif ( kind == 1 )\n"
	"\t\tmade = float3 ( left * left * left );\n"
	"\tif ( kind == 2 ) {\n"
	"\t\tfloat2 ends = saturate ( 1.0 - abs ( from.at ) );\n"
	"\t\tmade = float3 ( ends.x * ends.x * ends.y * ends.y * ends.y );\n"
	"\t}\n"
	"\tif ( kind == 3 )\n"
	"\t\tmade = flare_disc ( split );\n"
	"\tif ( kind == 4 )\n"
	"\t\tmade = flare_ring ( split );\n"
	"\tif ( kind == 5 )\n"
	"\t\tmade = flare_screen ( from.position.xy * post_knobs.h.xy );\n"
	"\treturn float4 ( made * post_knobs.b.rgb * from.share, 0.0 );\n"
	"}";

bool graphics::flares_begin ( flare_drawer& drawer, const post_drawer& post ) {

	stock::text source = stock::writer ( ).add ( post_shader_head ).add ( flares_shader_source ).take ( );
	shade::result vertex_code;
	shade::result pixel_code;
	gpu::pipeline_desc desc;

	drawer = flare_drawer ( );
	drawer.on = post.on;

	if ( !shaders_compile ( source.get ( ), "flare_vertex", vertex_code, drawer.problem ) || !shaders_compile ( source.get ( ), "flare_pixel", pixel_code, drawer.problem ) )
		return false;

	drawer.vertex = shaders_make ( post.on, vertex_code );
	drawer.pixel = shaders_make ( post.on, pixel_code );
	desc.vertex = drawer.vertex;
	desc.pixel = drawer.pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = post.layouts [ i ];

	desc.draw_data_size = POST_KNOBS * 4;
	desc.shape = gpu::topology::TRIANGLE_STRIP;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = post.light;
	desc.color_count = 1;
	desc.name = "flares under";
	drawer.copy = gpu::pipeline_make ( post.on, desc );
	desc.blends [ 0 ].on = true;
	desc.blends [ 0 ].color_from = gpu::blend_factor::ONE;
	desc.blends [ 0 ].color_to = gpu::blend_factor::ONE;
	desc.blends [ 0 ].alpha_from = gpu::blend_factor::ZERO;
	desc.blends [ 0 ].alpha_to = gpu::blend_factor::ONE;
	desc.name = "flares";
	drawer.add = gpu::pipeline_make ( post.on, desc );

	if ( !drawer.copy.value || !drawer.add.value )
		drawer.problem = stock::text ( "the pipelines for flares could not be made" );

	return drawer.problem.empty ( );

}

void graphics::flares_end ( flare_drawer& drawer ) {

	gpu::pipeline_destroy ( drawer.on, drawer.copy );
	gpu::pipeline_destroy ( drawer.on, drawer.add );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.pixel );
	drawer = flare_drawer ( );

}

bool graphics::flares_make ( gpu::device on, int32_t width, int32_t height, flare_picture& out ) {

	gpu::texture_desc desc;

	desc.width = width;
	desc.height = height;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COLOR_TARGET;
	desc.name = "light with flares";
	out.light = gpu::texture_make ( on, desc );

	return out.light.value != 0;

}

void graphics::flares_drop ( post_drawer& post, flare_picture& which ) {

	gpu::texture_destroy ( post.on, which.light );
	which.light = gpu::texture ( );
	post_chain_drop ( post, which.chain );

}

bool graphics::flares_place ( const flare_run& run, const flare_item& one, float* at, float& away ) {

	const float* by = run.view_projection;
	float point = one.sun ? 0.0f : 1.0f;
	float clip [ 4 ];

	for ( int32_t r = 0; r < 4; r++ )
		clip [ r ] = by [ r ] * one.position [ 0 ] + by [ 4 + r ] * one.position [ 1 ] + by [ 8 + r ] * one.position [ 2 ] + by [ 12 + r ] * point;

	if ( clip [ 3 ] <= 0.0001f )
		return false;

	at [ 0 ] = 0.5f + clip [ 0 ] / clip [ 3 ] * 0.5f;
	at [ 1 ] = 0.5f - clip [ 1 ] / clip [ 3 ] * 0.5f;
	away = one.sun ? 0.0f : clip [ 3 ];

	return true;

}

bool graphics::flares_part ( gpu::commands list, float* knobs, float across, float down, float wide, float high, int32_t kind, const float* color, float strength ) {

	knobs [ 0 ] = across;
	knobs [ 1 ] = down;
	knobs [ 2 ] = wide;
	knobs [ 3 ] = high;
	knobs [ 7 ] = static_cast < float > ( kind );

	for ( int32_t i = 0; i < 3; i++ )
		knobs [ 4 + i ] = color [ i ] * strength;

	return gpu::draw_data ( list, knobs, POST_KNOBS * 4 ) && gpu::draw ( list, 4 );

}

bool graphics::flares_item ( flare_drawer& drawer, gpu::commands list, const flare_run& run, const flare_item& one, float* knobs ) {

	float at [ 2 ] = { };
	float away = 0.0f;

	if ( !flares_place ( run, one, at, away ) )
		return true;

	float outside = stock::max ( stock::max ( -at [ 0 ], at [ 0 ] - 1.0f ), stock::max ( -at [ 1 ], at [ 1 ] - 1.0f ) );
	float left = 1.0f - stock::clamp ( outside / 0.15f, 0.0f, 1.0f );

	if ( left <= 0.0f )
		return true;

	float turn = one.turn * stock::pi_float / 180.0f;

	knobs [ 10 ] = one.fringe;
	knobs [ 12 ] = at [ 0 ];
	knobs [ 13 ] = at [ 1 ];
	knobs [ 14 ] = one.sun ? 100000.0f : stock::max ( away - one.near, 0.001f );
	knobs [ 15 ] = 0.008f;
	knobs [ 8 ] = 1.0f;
	knobs [ 9 ] = 0.0f;

	bool fine = flares_part ( list, knobs, at [ 0 ], at [ 1 ], 0.3f * one.size, 0.3f * one.size, FLARES_GLOW, one.color, left );

	if ( one.halo > 0.0f )
		fine = fine && flares_part ( list, knobs, at [ 0 ], at [ 1 ], 0.36f * one.size, 0.36f * one.size, FLARES_HALO, one.color, left * one.halo );

	for ( int32_t i = 0; i < one.ghosts; i++ ) {

		const flare_ghost& ghost = flares_ghosts [ i ];
		float along = 1.0f + ( ghost.along - 1.0f ) * one.spread;
		float color [ 3 ] = { ghost.color [ 0 ] * one.color [ 0 ], ghost.color [ 1 ] * one.color [ 1 ], ghost.color [ 2 ] * one.color [ 2 ] };

		fine = fine && flares_part ( list, knobs, at [ 0 ] + ( 0.5f - at [ 0 ] ) * along, at [ 1 ] + ( 0.5f - at [ 1 ] ) * along, ghost.size * one.size, ghost.size * one.size, FLARES_GHOST, color, left * 0.12f );

	}

	knobs [ 8 ] = stock::cos ( turn );
	knobs [ 9 ] = -stock::sin ( turn );

	if ( one.streak > 0.0f )
		fine = fine && flares_part ( list, knobs, at [ 0 ], at [ 1 ], 0.9f * one.size, 0.012f * one.size, FLARES_STREAK, one.color, left * one.streak );

	return fine;

}

bool graphics::flares_draw ( flare_drawer& drawer, post_drawer& post, gpu::commands list, const flare_run& run, gpu::texture light, flare_picture& into ) {

	tools::mark_scope marked ( "flares", tools::mark_group::PASS );
	const float white [ 3 ] = { 1.0f, 1.0f, 1.0f };
	float knobs [ POST_KNOBS ] = { };
	float shape = static_cast < float > ( run.height ) / static_cast < float > ( run.width );
	gpu::pass_desc pass;
	crease_lens lens;

	if ( run.screen.on ) {

		post_settings bright;

		bright.bloom = 1.0f;
		bright.bloom_threshold = run.screen.threshold;
		bright.bloom_spread = 0.15f;

		if ( !post_bloom ( post, list, light, gpu::texture ( ), run.width, run.height, into.chain, bright ) )
			return false;

	} else if ( into.chain.count > 0 ) {

		post_chain_drop ( post, into.chain );

	}

	const gpu::texture pictures [ POST_PICTURES ] = { light, run.surfaces ? run.surfaces->deep : gpu::texture ( ), { }, { }, { }, { }, into.chain.levels [ 0 ] };
	gpu::bind_set set = post_set_for ( post, pictures );

	if ( !set.value )
		return false;

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, into.light );
	pass.color_count = 1;
	pass.width = run.width;
	pass.height = run.height;
	pass.name = "flares";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( run.width ), static_cast < float > ( run.height ) );
	gpu::scissor_set ( list, 0, 0, run.width, run.height );
	knobs [ 8 ] = 1.0f;
	knobs [ 18 ] = 1.0f;

	bool fine = gpu::pipeline_set ( list, drawer.copy ) && gpu::bind_set_use ( list, 2, set ) && flares_part ( list, knobs, 0.5f, 0.5f, 0.5f, 0.5f, FLARES_COPY, white, 1.0f ) && gpu::pipeline_set ( list, drawer.add ) && gpu::bind_set_use ( list, 2, set );

	if ( run.screen.on ) {

		knobs [ 10 ] = run.screen.fringe;
		knobs [ 24 ] = static_cast < float > ( run.screen.ghosts );
		knobs [ 25 ] = run.screen.spread;
		knobs [ 26 ] = run.screen.halo;
		knobs [ 27 ] = 1.0f / shape;
		knobs [ 28 ] = 1.0f / static_cast < float > ( run.width );
		knobs [ 29 ] = 1.0f / static_cast < float > ( run.height );
		fine = fine && flares_part ( list, knobs, 0.5f, 0.5f, 0.5f, 0.5f, FLARES_SCREEN, run.screen.color, 1.0f );

	}

	if ( run.surfaces ) {

		creases_lens ( run.view_projection, run.eye, lens );
		knobs [ 16 ] = static_cast < float > ( run.surfaces->width );
		knobs [ 17 ] = static_cast < float > ( run.surfaces->height );
		knobs [ 18 ] = shape;

		for ( int32_t i = 0; i < 4; i++ )
			knobs [ 20 + i ] = lens.deep_by [ i ];

		for ( const flare_item& one : *run.items )
			fine = fine && flares_item ( drawer, list, run, one, knobs );

	}

	gpu::pass_end ( list );

	return fine;

}