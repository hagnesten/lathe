#include "graphics/post/post.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "tools/profiler/marks/marks.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"

constinit const char* const graphics::post_shader_source =
	"struct post_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 uv;\n"
	"}\n"
	"\n"
	"[draw] uniform post_knobs {\n"
	"\tfloat4 a;\n"
	"\tfloat4 b;\n"
	"\tfloat4 c;\n"
	"\tfloat4 d;\n"
	"}\n"
	"\n"
	"[material] texture2d post_source;\n"
	"[material] texture2d post_glow;\n"
	"[material] sampler post_filter;\n"
	"\n"
	"vertex post_to_pixel post_vertex ( uint corner : vertex_index ) {\n"
	"\tpost_to_pixel out;\n"
	"\tfloat2 at = float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) );\n"
	"\tout.position = float4 ( at.x * 2.0 - 1.0, at.y * 2.0 - 1.0, 0, 1 );\n"
	"\tout.uv = float2 ( at.x, 1.0 - at.y );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 post_down ( post_to_pixel from ) {\n"
	"\tfloat2 t = post_knobs.a.xy;\n"
	"\tfloat3 sum = sample ( post_source, post_filter, from.uv + float2 ( -t.x, -t.y ) ).rgb;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( t.x, -t.y ) ).rgb;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( -t.x, t.y ) ).rgb;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( t.x, t.y ) ).rgb;\n"
	"\tsum = sum * 0.25;\n"
	"\tif ( post_knobs.a.w > 0.5 ) {\n"
	"\t\tsum = sum * post_knobs.b.x;\n"
	"\t\tfloat bright = max ( max ( sum.r, sum.g ), sum.b );\n"
	"\t\tfloat knee = post_knobs.a.z * 0.5 + 0.00001;\n"
	"\t\tfloat soft = clamp ( bright - post_knobs.a.z + knee, 0.0, 2.0 * knee );\n"
	"\t\tsoft = soft * soft / ( 4.0 * knee );\n"
	"\t\tsum = sum * ( max ( soft, bright - post_knobs.a.z ) / max ( bright, 0.00001 ) );\n"
	"\t\tsum = min ( sum, float3 ( post_knobs.b.y ) );\n"
	"\t}\n"
	"\treturn float4 ( max ( sum, float3 ( 0.0 ) ), 1 );\n"
	"}\n"
	"\n"
	"pixel float4 post_up ( post_to_pixel from ) {\n"
	"\tfloat2 t = post_knobs.a.xy;\n"
	"\tfloat3 sum = sample ( post_source, post_filter, from.uv ).rgb * 4.0;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( t.x, 0 ) ).rgb * 2.0;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( -t.x, 0 ) ).rgb * 2.0;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( 0, t.y ) ).rgb * 2.0;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( 0, -t.y ) ).rgb * 2.0;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( t.x, t.y ) ).rgb;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( -t.x, t.y ) ).rgb;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( t.x, -t.y ) ).rgb;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( -t.x, -t.y ) ).rgb;\n"
	"\treturn float4 ( sum * ( post_knobs.a.z / 16.0 ), 0 );\n"
	"}\n"
	"\n"
	"float3 post_shown ( float3 light ) {\n"
	"\tfloat3 c = clamp ( light, float3 ( 0.0 ), float3 ( 1.0 ) );\n"
	"\tfloat3 high = pow ( c, float3 ( 1.0 / 2.4 ) ) * 1.055 - float3 ( 0.055 );\n"
	"\treturn lerp ( high, c * 12.92, step ( c, float3 ( 0.0031308 ) ) );\n"
	"}\n"
	"\n"
	"float post_luma ( float3 c ) {\n"
	"\tfloat l = dot ( max ( c, float3 ( 0.0 ) ), float3 ( 0.2126, 0.7152, 0.0722 ) );\n"
	"\treturn sqrt ( l / ( 1.0 + l ) );\n"
	"}\n"
	"\n"
	"pixel float4 post_finish ( post_to_pixel from ) {\n"
	"\tfloat4 seen = sample ( post_source, post_filter, from.uv );\n"
	"\tfloat3 raw = seen.rgb;\n"
	"\tif ( post_knobs.d.z > 0.0 ) {\n"
	"\t\tfloat2 t = post_knobs.d.xy;\n"
	"\t\tfloat m = post_luma ( raw );\n"
	"\t\tfloat up = post_luma ( sample ( post_source, post_filter, from.uv + float2 ( 0.0, -t.y ) ).rgb );\n"
	"\t\tfloat down = post_luma ( sample ( post_source, post_filter, from.uv + float2 ( 0.0, t.y ) ).rgb );\n"
	"\t\tfloat left = post_luma ( sample ( post_source, post_filter, from.uv + float2 ( -t.x, 0.0 ) ).rgb );\n"
	"\t\tfloat right = post_luma ( sample ( post_source, post_filter, from.uv + float2 ( t.x, 0.0 ) ).rgb );\n"
	"\t\tfloat high = max ( max ( max ( up, down ), max ( left, right ) ), m );\n"
	"\t\tfloat low = min ( min ( min ( up, down ), min ( left, right ) ), m );\n"
	"\t\tfloat range = high - low;\n"
	"\t\tif ( range > max ( 0.05, high * 0.12 ) ) {\n"
	"\t\t\tfloat up_left = post_luma ( sample ( post_source, post_filter, from.uv + float2 ( -t.x, -t.y ) ).rgb );\n"
	"\t\t\tfloat up_right = post_luma ( sample ( post_source, post_filter, from.uv + float2 ( t.x, -t.y ) ).rgb );\n"
	"\t\t\tfloat down_left = post_luma ( sample ( post_source, post_filter, from.uv + float2 ( -t.x, t.y ) ).rgb );\n"
	"\t\t\tfloat down_right = post_luma ( sample ( post_source, post_filter, from.uv + float2 ( t.x, t.y ) ).rgb );\n"
	"\t\t\tfloat rows = abs ( up + down - 2.0 * m ) * 2.0 + abs ( up_left + down_left - 2.0 * left ) + abs ( up_right + down_right - 2.0 * right );\n"
	"\t\t\tfloat columns = abs ( left + right - 2.0 * m ) * 2.0 + abs ( up_left + up_right - 2.0 * up ) + abs ( down_left + down_right - 2.0 * down );\n"
	"\t\t\tfloat2 across = float2 ( t.x, 0.0 );\n"
	"\t\t\tfloat2 along = float2 ( 0.0, t.y );\n"
	"\t\t\tfloat before = left;\n"
	"\t\t\tfloat after = right;\n"
	"\t\t\tif ( rows >= columns ) {\n"
	"\t\t\t\tacross = float2 ( 0.0, t.y );\n"
	"\t\t\t\talong = float2 ( t.x, 0.0 );\n"
	"\t\t\t\tbefore = up;\n"
	"\t\t\t\tafter = down;\n"
	"\t\t\t}\n"
	"\t\t\tfloat other = after;\n"
	"\t\t\tif ( abs ( before - m ) >= abs ( after - m ) ) {\n"
	"\t\t\t\tacross = across * -1.0;\n"
	"\t\t\t\tother = before;\n"
	"\t\t\t}\n"
	"\t\t\tfloat edge = ( m + other ) * 0.5;\n"
	"\t\t\tfloat enough = abs ( other - m ) * 0.25;\n"
	"\t\t\tfloat2 start = from.uv + across * 0.5;\n"
	"\t\t\tfloat2 back = start - along;\n"
	"\t\t\tfloat2 ahead = start + along;\n"
	"\t\t\tfloat end_back = post_luma ( sample ( post_source, post_filter, back ).rgb ) - edge;\n"
	"\t\t\tfloat end_ahead = post_luma ( sample ( post_source, post_filter, ahead ).rgb ) - edge;\n"
	"\t\t\tbool back_done = abs ( end_back ) >= enough;\n"
	"\t\t\tbool ahead_done = abs ( end_ahead ) >= enough;\n"
	"\t\t\tfor ( int i = 0; i < 10; i++ ) {\n"
	"\t\t\t\tfloat stride = i < 4 ? 1.0 : ( i < 7 ? 2.0 : 4.0 );\n"
	"\t\t\t\tif ( !back_done ) {\n"
	"\t\t\t\t\tback = back - along * stride;\n"
	"\t\t\t\t\tend_back = post_luma ( sample ( post_source, post_filter, back ).rgb ) - edge;\n"
	"\t\t\t\t\tback_done = abs ( end_back ) >= enough;\n"
	"\t\t\t\t}\n"
	"\t\t\t\tif ( !ahead_done ) {\n"
	"\t\t\t\t\tahead = ahead + along * stride;\n"
	"\t\t\t\t\tend_ahead = post_luma ( sample ( post_source, post_filter, ahead ).rgb ) - edge;\n"
	"\t\t\t\t\tahead_done = abs ( end_ahead ) >= enough;\n"
	"\t\t\t\t}\n"
	"\t\t\t}\n"
	"\t\t\tfloat reach = dot ( along, along );\n"
	"\t\t\tfloat to_back = dot ( from.uv - back, along ) / reach;\n"
	"\t\t\tfloat to_ahead = dot ( ahead - from.uv, along ) / reach;\n"
	"\t\t\tfloat end_near = to_back < to_ahead ? end_back : end_ahead;\n"
	"\t\t\tfloat blend = 0.0;\n"
	"\t\t\tif ( end_near * ( m - edge ) < 0.0 )\n"
	"\t\t\t\tblend = 0.5 - min ( to_back, to_ahead ) / ( to_back + to_ahead );\n"
	"\t\t\tfloat average = ( 2.0 * ( up + down + left + right ) + up_left + up_right + down_left + down_right ) / 12.0;\n"
	"\t\t\tfloat part = smoothstep ( 0.0, 1.0, clamp ( abs ( average - m ) / range, 0.0, 1.0 ) );\n"
	"\t\t\tblend = max ( blend, part * part * 0.75 ) * post_knobs.d.z;\n"
	"\t\t\traw = sample ( post_source, post_filter, from.uv + across * blend ).rgb;\n"
	"\t\t}\n"
	"\t}\n"
	"\tfloat3 c = raw * post_knobs.a.x;\n"
	"\tif ( post_knobs.a.y > 0 )\n"
	"\t\tc += sample ( post_glow, post_filter, from.uv ).rgb * post_knobs.a.y;\n"
	"\tif ( post_knobs.a.z > 1.5 ) {\n"
	"\t\tc = max ( c, float3 ( 0.0 ) );\n"
	"\t\tc = ( c * ( c * 2.51 + 0.03 ) ) / ( c * ( c * 2.43 + 0.59 ) + 0.14 );\n"
	"\t} else if ( post_knobs.a.z > 0.5 ) {\n"
	"\t\tfloat low = min ( min ( c.r, c.g ), c.b );\n"
	"\t\tfloat offset = low < 0.08 ? low - 6.25 * low * low : 0.04;\n"
	"\t\tc = c - float3 ( offset );\n"
	"\t\tfloat peak = max ( max ( c.r, c.g ), c.b );\n"
	"\t\tif ( peak >= post_knobs.c.x ) {\n"
	"\t\t\tfloat d = 1.0 - post_knobs.c.x;\n"
	"\t\t\tfloat fresh = 1.0 - d * d / ( peak + d - post_knobs.c.x );\n"
	"\t\t\tc = c * ( fresh / peak );\n"
	"\t\t\tfloat g = 1.0 - 1.0 / ( post_knobs.c.y * ( peak - fresh ) + 1.0 );\n"
	"\t\t\tc = lerp ( c, float3 ( fresh ), g );\n"
	"\t\t}\n"
	"\t}\n"
	"\tc = post_shown ( c );\n"
	"\tif ( post_knobs.b.z > 0.5 ) {\n"
	"\t\tfloat luma = dot ( c, float3 ( 0.2126, 0.7152, 0.0722 ) );\n"
	"\t\tc = lerp ( float3 ( luma ), c, post_knobs.b.x );\n"
	"\t\tc = ( c - float3 ( 0.5 ) ) * post_knobs.b.y + float3 ( 0.5 );\n"
	"\t\tfloat2 off = from.uv - float2 ( 0.5 );\n"
	"\t\tc = c * ( 1.0 - post_knobs.a.w * smoothstep ( 0.1, 0.5, dot ( off, off ) ) );\n"
	"\t}\n"
	"\treturn float4 ( clamp ( c, float3 ( 0.0 ), float3 ( 1.0 ) ), clamp ( seen.a, 0.0, 1.0 ) );\n"
	"}\n"
	"\n"
	"pixel float4 post_over ( post_to_pixel from ) {\n"
	"\tfloat4 seen = sample ( post_source, post_filter, from.uv );\n"
	"\treturn float4 ( post_shown ( seen.rgb ), clamp ( seen.a, 0.0, 1.0 ) );\n"
	"}";

bool graphics::post_begin ( post_drawer& drawer, gpu::device on, gpu::format light, gpu::format picture ) {

	drawer = post_drawer ( );
	drawer.on = on;
	drawer.light = light;

	shade::result vertex_code;
	shade::result down_code;
	shade::result up_code;
	shade::result finish_code;
	shade::result over_code;

	if ( !shaders_compile ( post_shader_source, "post_vertex", vertex_code, drawer.problem ) || !shaders_compile ( post_shader_source, "post_down", down_code, drawer.problem ) || !shaders_compile ( post_shader_source, "post_up", up_code, drawer.problem ) || !shaders_compile ( post_shader_source, "post_finish", finish_code, drawer.problem ) || !shaders_compile ( post_shader_source, "post_over", over_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &finish_code.reflect };
	gpu::sampler_desc filter;

	drawer.vertex = shaders_make ( on, vertex_code );
	drawer.down = shaders_make ( on, down_code );
	drawer.up = shaders_make ( on, up_code );
	drawer.finish = shaders_make ( on, finish_code );
	drawer.over = shaders_make ( on, over_code );
	drawer.source_binding = shaders_binding ( finish_code.reflect, "post_source" );
	drawer.glow_binding = shaders_binding ( finish_code.reflect, "post_glow" );
	drawer.filter_binding = shaders_binding ( finish_code.reflect, "post_filter" );
	filter.larger = gpu::filter::LINEAR;
	filter.smaller = gpu::filter::LINEAR;
	filter.between_mips = gpu::filter::NEAREST;
	filter.u = gpu::address::CLAMP;
	filter.v = gpu::address::CLAMP;
	filter.name = "post";
	drawer.filter = gpu::sampler_make ( on, filter );

	if ( !shaders_layouts ( on, stages, 2, drawer.layouts ) || !drawer.vertex.value || !drawer.down.value || !drawer.up.value || !drawer.finish.value || !drawer.over.value || !drawer.filter.value ) {

		drawer.problem = stock::text ( "the post shaders, layouts or sampler could not be made" );

		return false;

	}

	drawer.down_pipeline = post_pipeline ( drawer, drawer.down, light, gpu::blend_desc ( ), "bloom down" );
	drawer.up_pipeline = post_pipeline ( drawer, drawer.up, light, gpu::blend_add ( ), "bloom up" );
	drawer.finish_pipeline = post_pipeline ( drawer, drawer.finish, picture, gpu::blend_desc ( ), "post finish" );
	drawer.over_pipeline = post_pipeline ( drawer, drawer.over, picture, gpu::blend_alpha ( ), "post over" );

	if ( !drawer.down_pipeline.value || !drawer.up_pipeline.value || !drawer.finish_pipeline.value || !drawer.over_pipeline.value ) {

		drawer.problem = stock::text ( "the post pipelines could not be made" );

		return false;

	}

	return true;

}

gpu::pipeline graphics::post_pipeline ( post_drawer& drawer, gpu::shader pixel, gpu::format into, const gpu::blend_desc& blend, const char* name ) {

	gpu::pipeline_desc desc;

	desc.vertex = drawer.vertex;
	desc.pixel = pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = drawer.layouts [ i ];

	desc.draw_data_size = POST_KNOB_BYTES;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = into;
	desc.blends [ 0 ] = blend;
	desc.color_count = 1;
	desc.name = name;

	return gpu::pipeline_make ( drawer.on, desc );

}

void graphics::post_end ( post_drawer& drawer ) {

	for ( const post_set& one : drawer.sets )
		gpu::bind_set_destroy ( drawer.on, one.set );

	gpu::pipeline_destroy ( drawer.on, drawer.down_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.up_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.finish_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.over_pipeline );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.down );
	gpu::shader_destroy ( drawer.on, drawer.up );
	gpu::shader_destroy ( drawer.on, drawer.finish );
	gpu::shader_destroy ( drawer.on, drawer.over );

	for ( int32_t i = 0; i < 4; i++ )
		gpu::bind_layout_destroy ( drawer.on, drawer.layouts [ i ] );

	gpu::sampler_destroy ( drawer.on, drawer.filter );
	drawer = post_drawer ( );

}

bool graphics::post_chain_make ( post_drawer& drawer, post_chain& chain, int32_t width, int32_t height ) {

	int32_t wide = stock::max ( width / 2, 1 );
	int32_t high = stock::max ( height / 2, 1 );

	if ( chain.count > 0 && chain.widths [ 0 ] == wide && chain.heights [ 0 ] == high )
		return true;

	post_chain_drop ( drawer, chain );

	for ( int32_t i = 0; i < POST_BLOOM_LEVELS; i++ ) {

		gpu::texture_desc level;

		level.width = wide;
		level.height = high;
		level.pixels = drawer.light;
		level.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
		level.name = "bloom";
		chain.levels [ i ] = gpu::texture_make ( drawer.on, level );
		chain.widths [ i ] = wide;
		chain.heights [ i ] = high;

		if ( !chain.levels [ i ].value ) {

			post_chain_drop ( drawer, chain );

			return false;

		}

		chain.count = i + 1;

		if ( wide == 1 && high == 1 )
			break;

		wide = stock::max ( wide / 2, 1 );
		high = stock::max ( high / 2, 1 );

	}

	return true;

}

void graphics::post_chain_drop ( post_drawer& drawer, post_chain& chain ) {

	for ( int32_t i = 0; i < chain.count; i++ )
		gpu::texture_destroy ( drawer.on, chain.levels [ i ] );

	chain = post_chain ( );

}

gpu::bind_set graphics::post_set_for ( post_drawer& drawer, gpu::texture source, gpu::texture glow ) {

	for ( const post_set& one : drawer.sets )
		if ( one.source == source.value && one.glow == glow.value )
			return one.set;

	if ( drawer.sets.count ( ) >= POST_SETS_MOST ) {

		for ( const post_set& one : drawer.sets )
			gpu::bind_set_destroy ( drawer.on, one.set );

		drawer.sets.clear ( );

	}

	gpu::bind_item items [ 3 ];
	post_set made;

	items [ 0 ].slot = drawer.source_binding;
	items [ 0 ].picture = gpu::texture_view ( drawer.on, source );
	items [ 1 ].slot = drawer.glow_binding;
	items [ 1 ].picture = gpu::texture_view ( drawer.on, glow );
	items [ 2 ].slot = drawer.filter_binding;
	items [ 2 ].filter = drawer.filter;
	made.source = source.value;
	made.glow = glow.value;
	made.set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 2 ], items, 3 );

	if ( made.set.value )
		drawer.sets.push ( made );

	return made.set;

}

bool graphics::post_pass ( post_drawer& drawer, gpu::commands list, gpu::pipeline pipeline, gpu::texture into, int32_t width, int32_t height, bool keep, gpu::texture source, gpu::texture glow, const float* knobs, const char* name ) {

	gpu::bind_set set = post_set_for ( drawer, source, glow );
	gpu::pass_desc pass;

	if ( !set.value )
		return false;

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, into );
	pass.colors [ 0 ].load = keep ? gpu::load_choice::LOAD : gpu::load_choice::CLEAR;
	pass.color_count = 1;
	pass.width = width;
	pass.height = height;
	pass.name = name;

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( width ), static_cast < float > ( height ) );
	gpu::scissor_set ( list, 0, 0, width, height );

	bool fine = gpu::pipeline_set ( list, pipeline ) && gpu::draw_data ( list, knobs, POST_KNOB_BYTES ) && gpu::bind_set_use ( list, 2, set ) && gpu::draw ( list, 3 );

	gpu::pass_end ( list );
	drawer.passes++;

	return fine;

}

bool graphics::post_bloom ( post_drawer& drawer, gpu::commands list, gpu::texture light, int32_t width, int32_t height, post_chain& chain, const post_settings& settings ) {

	tools::mark_scope marked ( "bloom", tools::mark_group::PASS );

	if ( !post_chain_make ( drawer, chain, width, height ) )
		return false;

	float knobs [ 16 ] = { };

	knobs [ 0 ] = 1.0f / static_cast < float > ( stock::max ( width, 1 ) );
	knobs [ 1 ] = 1.0f / static_cast < float > ( stock::max ( height, 1 ) );
	knobs [ 2 ] = stock::max ( settings.bloom_threshold, 0.0f );
	knobs [ 3 ] = 1.0f;
	knobs [ 4 ] = stock::exp2 ( settings.exposure );
	knobs [ 5 ] = POST_GLOW_MOST;

	bool fine = post_pass ( drawer, list, drawer.down_pipeline, chain.levels [ 0 ], chain.widths [ 0 ], chain.heights [ 0 ], false, light, light, knobs, "bloom down" );

	knobs [ 3 ] = 0.0f;

	for ( int32_t i = 1; fine && i < chain.count; i++ ) {

		knobs [ 0 ] = 1.0f / static_cast < float > ( chain.widths [ i - 1 ] );
		knobs [ 1 ] = 1.0f / static_cast < float > ( chain.heights [ i - 1 ] );
		fine = post_pass ( drawer, list, drawer.down_pipeline, chain.levels [ i ], chain.widths [ i ], chain.heights [ i ], false, chain.levels [ i - 1 ], chain.levels [ i - 1 ], knobs, "bloom down" );

	}

	for ( int32_t i = chain.count - 1; fine && i > 0; i-- ) {

		knobs [ 0 ] = 1.0f / static_cast < float > ( chain.widths [ i ] );
		knobs [ 1 ] = 1.0f / static_cast < float > ( chain.heights [ i ] );
		knobs [ 2 ] = 1.0f;
		fine = post_pass ( drawer, list, drawer.up_pipeline, chain.levels [ i - 1 ], chain.widths [ i - 1 ], chain.heights [ i - 1 ], true, chain.levels [ i ], chain.levels [ i ], knobs, "bloom up" );

	}

	return fine;

}

void graphics::post_finish_knobs ( const post_settings& settings, float* out ) {

	for ( int32_t i = 0; i < 16; i++ )
		out [ i ] = 0.0f;

	out [ 0 ] = stock::exp2 ( settings.exposure );
	out [ 1 ] = stock::max ( settings.bloom, 0.0f ) / static_cast < float > ( POST_BLOOM_LEVELS );
	out [ 2 ] = static_cast < float > ( settings.tone );
	out [ 3 ] = stock::clamp ( settings.vignette, 0.0f, 1.0f );
	out [ 4 ] = stock::max ( settings.saturation, 0.0f );
	out [ 5 ] = stock::max ( settings.contrast, 0.0f );
	out [ 6 ] = settings.saturation != 1.0f || settings.contrast != 1.0f || settings.vignette != 0.0f ? 1.0f : 0.0f;
	out [ 8 ] = POST_NEUTRAL_START;
	out [ 9 ] = POST_NEUTRAL_FADE;
	out [ 14 ] = stock::clamp ( settings.smoothing, 0.0f, 1.0f );

}

bool graphics::post_finish ( post_drawer& drawer, gpu::commands list, gpu::texture light, gpu::texture glow, gpu::texture picture, int32_t width, int32_t height, const post_settings& settings ) {

	tools::mark_scope marked ( "post finish", tools::mark_group::PASS );
	float knobs [ 16 ] = { };

	post_finish_knobs ( settings, knobs );
	knobs [ 12 ] = 1.0f / static_cast < float > ( stock::max ( width, 1 ) );
	knobs [ 13 ] = 1.0f / static_cast < float > ( stock::max ( height, 1 ) );

	if ( !glow.value ) {

		glow = light;
		knobs [ 1 ] = 0.0f;

	}

	return post_pass ( drawer, list, drawer.finish_pipeline, picture, width, height, false, light, glow, knobs, "post finish" );

}

bool graphics::post_over ( post_drawer& drawer, gpu::commands list, gpu::texture handles, gpu::texture picture, int32_t width, int32_t height ) {

	float knobs [ 16 ] = { };

	return post_pass ( drawer, list, drawer.over_pipeline, picture, width, height, true, handles, handles, knobs, "post over" );

}

void graphics::post_tone ( int32_t tone, const float* in, float* out ) {

	float c [ 3 ] = { in [ 0 ], in [ 1 ], in [ 2 ] };

	if ( tone == POST_TONE_FILMIC ) {

		for ( int32_t i = 0; i < 3; i++ ) {

			float x = stock::max ( c [ i ], 0.0f );

			c [ i ] = ( x * ( x * 2.51f + 0.03f ) ) / ( x * ( x * 2.43f + 0.59f ) + 0.14f );

		}

	} else if ( tone == POST_TONE_NEUTRAL ) {

		float low = stock::min ( stock::min ( c [ 0 ], c [ 1 ] ), c [ 2 ] );
		float offset = low < 0.08f ? low - 6.25f * low * low : 0.04f;

		for ( int32_t i = 0; i < 3; i++ )
			c [ i ] -= offset;

		float peak = stock::max ( stock::max ( c [ 0 ], c [ 1 ] ), c [ 2 ] );

		if ( peak >= POST_NEUTRAL_START ) {

			float d = 1.0f - POST_NEUTRAL_START;
			float fresh = 1.0f - d * d / ( peak + d - POST_NEUTRAL_START );
			float g = 1.0f - 1.0f / ( POST_NEUTRAL_FADE * ( peak - fresh ) + 1.0f );

			for ( int32_t i = 0; i < 3; i++ ) {

				c [ i ] *= fresh / peak;
				c [ i ] += ( fresh - c [ i ] ) * g;

			}

		}

	}

	for ( int32_t i = 0; i < 3; i++ )
		out [ i ] = stock::clamp ( c [ i ], 0.0f, 1.0f );

}

bool graphics::post_plain ( const post_settings& settings ) {

	return settings.exposure == 0.0f && settings.tone == POST_TONE_NONE && !( settings.bloom > 0.0f ) && settings.vignette == 0.0f && settings.saturation == 1.0f && settings.contrast == 1.0f;

}