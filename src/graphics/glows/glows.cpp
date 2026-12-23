#include "graphics/glows/glows.h"
#include "graphics/shaders/shaders.h"
#include "tools/profiler/marks/marks.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

constinit const char* const graphics::glows_shader_source =
	"\n"
	"\n"
	"pixel float4 glows_gather ( post_to_pixel from ) {\n"
	"\tfloat3 sum = float3 ( 0.0 );\n"
	"\tfor ( int i = 0; i < 16; i++ ) {\n"
	"\t\tfloat2 at = ( floor ( from.position.xy ) + ( float2 ( float ( i % 4 ), float ( i / 4 ) ) + 0.5 ) * 0.25 ) * post_knobs.c.xy;\n"
	"\t\tif ( at.x < 1.0 && at.y < 1.0 )\n"
	"\t\t\tsum += sample ( post_source, post_filter, at ).rgb;\n"
	"\t}\n"
	"\treturn float4 ( post_bright ( sum * 0.0625 ), 0 );\n"
	"}\n"
	"\n"
	"pixel float4 glows_turn ( post_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tbool down = post_knobs.a.x > 0.5;\n"
	"\tint along = down ? at.y : at.x;\n"
	"\tint block = int ( post_knobs.a.y );\n"
	"\tint first = along / ( block * 8 ) * block + along % block;\n"
	"\tint apart = int ( post_knobs.b.x ) / 8;\n"
	"\tfloat4 sum = float4 ( 0.0 );\n"
	"\tfor ( int i = 0; i < 8; i++ ) {\n"
	"\t\tint place = first + i * apart;\n"
	"\t\tfloat4 wave = load ( post_source, down ? int2 ( at.x, place ) : int2 ( place, at.y ), 0 );\n"
	"\t\tfloat turn = float ( i * ( along % ( block * 8 ) ) ) * post_knobs.a.z;\n"
	"\t\tsum += wave * cos ( turn ) + float4 ( -wave.y, wave.x, -wave.w, wave.z ) * sin ( turn );\n"
	"\t}\n"
	"\treturn sum * post_knobs.a.w;\n"
	"}\n"
	"\n"
	"pixel float4 glows_shape ( post_to_pixel from ) {\n"
	"\tfloat2 at = floor ( from.position.xy );\n"
	"\tat = ( at - step ( float2 ( post_knobs.b.x * 0.5 ), at ) * post_knobs.b.x ) * post_knobs.b.y;\n"
	"\tif ( max ( abs ( at.x ), abs ( at.y ) ) > 0.5 )\n"
	"\t\treturn float4 ( 0.0 );\n"
	"\tfloat finer = log2 ( max ( float ( int2 ( size ( post_source ) ).x ) * post_knobs.b.y, 1.0 ) );\n"
	"\treturn float4 ( sample_level ( post_source, post_filter, at + 0.5, finer ).rgb, 0 );\n"
	"}\n"
	"\n"
	"float2 glows_times ( float2 a, float2 b ) {\n"
	"\treturn float2 ( a.x * b.x - a.y * b.y, a.x * b.y + a.y * b.x );\n"
	"}\n"
	"\n"
	"pixel float4 glows_join ( post_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tint side = int ( post_knobs.b.x );\n"
	"\tint2 across = int2 ( ( side - at.x ) % side, ( side - at.y ) % side );\n"
	"\tfloat4 light = load ( post_source, at, 0 );\n"
	"\tfloat4 light_across = load ( post_source, across, 0 );\n"
	"\tfloat4 shape = load ( post_glow, at, 0 );\n"
	"\tfloat4 shape_across = load ( post_glow, across, 0 );\n"
	"\tfloat2 red = glows_times ( float2 ( light.x + light_across.x, light.y - light_across.y ), float2 ( shape.x + shape_across.x, shape.y - shape_across.y ) ) * 0.25;\n"
	"\tfloat2 green = glows_times ( float2 ( light.y + light_across.y, light_across.x - light.x ), float2 ( shape.y + shape_across.y, shape_across.x - shape.x ) ) * 0.25;\n"
	"\tfloat whole = max ( dot ( load ( post_glow, int2 ( 0, 0 ), 0 ).xyz, float3 ( 0.2126, 0.7152, 0.0722 ) ), 0.000001 );\n"
	"\treturn float4 ( red + float2 ( -green.y, green.x ), glows_times ( light.zw, shape.zw ) ) / whole;\n"
	"}\n"
	"\n"
	"pixel float4 glows_lay ( post_to_pixel from ) {\n"
	"\tfloat2 at = from.uv / post_knobs.c.xy - 0.5;\n"
	"\tfloat2 first = floor ( at );\n"
	"\tfloat2 part = at - first;\n"
	"\tint2 most = int2 ( int ( post_knobs.b.x ) - 1 );\n"
	"\tfloat3 sum = float3 ( 0.0 );\n"
	"\tfor ( int i = 0; i < 4; i++ ) {\n"
	"\t\tint2 beside = int2 ( i % 2, i / 2 );\n"
	"\t\tfloat share = ( beside.x == 1 ? part.x : 1.0 - part.x ) * ( beside.y == 1 ? part.y : 1.0 - part.y );\n"
	"\t\tsum += load ( post_source, clamp ( int2 ( first ) + beside, int2 ( 0 ), most ), 0 ).rgb * share;\n"
	"\t}\n"
	"\treturn float4 ( max ( sum, float3 ( 0.0 ) ), 1 );\n"
	"}";

bool graphics::glows_begin ( post_drawer& drawer, const char* source ) {

	const char* names [ POST_GLOW_PASSES ] = { "glows_gather", "glows_turn", "glows_shape", "glows_join", "glows_lay" };

	for ( int32_t i = 0; i < POST_GLOW_PASSES; i++ ) {

		shade::result code;

		if ( !shaders_compile ( source, names [ i ], code, drawer.problem ) )
			return false;

		drawer.glow_shaders [ i ] = shaders_make ( drawer.on, code );
		drawer.glow_pipelines [ i ] = post_pipeline ( drawer, drawer.glow_shaders [ i ], i == GLOWS_LAY ? drawer.light : gpu::format::RGBA32_FLOAT, gpu::blend_desc ( ), names [ i ] );

		if ( drawer.glow_pipelines [ i ].value )
			continue;

		drawer.problem = stock::text ( "the pipelines that give bloom a shape could not be made" );

		return false;

	}

	return true;

}

void graphics::glows_end ( post_drawer& drawer ) {

	for ( int32_t i = 0; i < POST_GLOW_PASSES; i++ ) {

		gpu::pipeline_destroy ( drawer.on, drawer.glow_pipelines [ i ] );
		gpu::shader_destroy ( drawer.on, drawer.glow_shaders [ i ] );

	}

}

void graphics::glows_drop ( post_drawer& drawer, glow_picture& which ) {

	gpu::texture_destroy ( drawer.on, which.turned [ 0 ] );
	gpu::texture_destroy ( drawer.on, which.turned [ 1 ] );
	gpu::texture_destroy ( drawer.on, which.shape );
	which = glow_picture ( );

}

graphics::glow_plan graphics::glows_plan ( gpu::texture shape, int32_t width, int32_t height, float size ) {

	glow_plan made;
	int32_t longest = stock::max ( width, height );

	made.shape = shape.value;
	made.side = longest <= GLOWS_SMALL_MOST ? GLOWS_SIDE_SMALL : GLOWS_SIDE;
	made.across = static_cast < float > ( height ) * stock::clamp ( size, 0.01f, 2.0f );
	made.texel = ( static_cast < float > ( longest ) + made.across * 0.5f ) / static_cast < float > ( made.side );

	return made;

}

bool graphics::glows_make ( post_drawer& drawer, int32_t side, glow_picture& out ) {

	gpu::texture* all [ 3 ] = { &out.turned [ 0 ], &out.turned [ 1 ], &out.shape };
	gpu::texture_desc desc;
	bool fine = true;

	desc.width = side;
	desc.height = side;
	desc.pixels = gpu::format::RGBA32_FLOAT;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "glow";

	for ( gpu::texture* one : all ) {

		*one = gpu::texture_make ( drawer.on, desc );
		fine = fine && one->value;

	}

	if ( !fine )
		glows_drop ( drawer, out );

	return fine;

}

bool graphics::glows_turn ( post_drawer& drawer, gpu::commands list, glow_picture& work, bool back ) {

	int32_t side = work.made.side;
	float knobs [ POST_KNOBS ] = { };
	bool fine = true;

	knobs [ 4 ] = static_cast < float > ( side );

	for ( int32_t axis = 0; axis < 2; axis++ )
		for ( int32_t block = 1; fine && block < side; block *= GLOWS_RADIX ) {

			const gpu::texture from [ POST_PICTURES ] = { work.turned [ 0 ] };
			bool last = block * GLOWS_RADIX >= side;

			knobs [ 0 ] = static_cast < float > ( axis );
			knobs [ 1 ] = static_cast < float > ( block );
			knobs [ 2 ] = ( back ? 2.0f : -2.0f ) * stock::pi_float / static_cast < float > ( block * GLOWS_RADIX );
			knobs [ 3 ] = back && last ? 1.0f / static_cast < float > ( side ) : 1.0f;
			fine = post_pass ( drawer, list, drawer.glow_pipelines [ GLOWS_TURN ], work.turned [ 1 ], side, side, false, from, knobs, "glow turn" );
			stock::swap ( work.turned [ 0 ], work.turned [ 1 ] );

		}

	return fine;

}

bool graphics::glows_draw ( post_drawer& drawer, gpu::commands list, const post_light& from, gpu::texture shape, int32_t width, int32_t height, const post_settings& settings, post_chain& chain, glow_picture& work ) {

	tools::mark_scope marked ( "shaped bloom", tools::mark_group::PASS );
	glow_plan plan = glows_plan ( shape, width, height, settings.bloom_shape_size );
	bool same = work.made.shape == plan.shape && work.made.side == plan.side && work.made.texel == plan.texel && work.made.across == plan.across;
	float side = static_cast < float > ( plan.side );
	float knobs [ POST_KNOBS ] = { };

	if ( work.made.side != plan.side )
		glows_drop ( drawer, work );

	if ( !post_chain_make ( drawer, chain, width, height ) || ( !work.shape.value && !glows_make ( drawer, plan.side, work ) ) )
		return false;

	work.made = plan;
	knobs [ 4 ] = side;

	if ( !same ) {

		const gpu::texture drawn [ POST_PICTURES ] = { shape };

		work.made.shape = 0;
		knobs [ 5 ] = plan.texel / plan.across;

		if ( !post_pass ( drawer, list, drawer.glow_pipelines [ GLOWS_SHAPE ], work.turned [ 0 ], plan.side, plan.side, false, drawn, knobs, "glow shape" ) || !glows_turn ( drawer, list, work, false ) )
			return false;

		stock::swap ( work.turned [ 0 ], work.shape );
		work.made.shape = plan.shape;

	}

	const gpu::texture lit [ POST_PICTURES ] = { from.light, { }, from.eye };

	post_bright_knobs ( settings, from.eye, knobs );
	knobs [ 8 ] = plan.texel / static_cast < float > ( width );
	knobs [ 9 ] = plan.texel / static_cast < float > ( height );

	if ( !post_pass ( drawer, list, drawer.glow_pipelines [ GLOWS_GATHER ], work.turned [ 0 ], plan.side, plan.side, false, lit, knobs, "glow gather" ) || !glows_turn ( drawer, list, work, false ) )
		return false;

	const gpu::texture joined [ POST_PICTURES ] = { work.turned [ 0 ], work.shape };

	knobs [ 4 ] = side;

	if ( !post_pass ( drawer, list, drawer.glow_pipelines [ GLOWS_JOIN ], work.turned [ 1 ], plan.side, plan.side, false, joined, knobs, "glow join" ) )
		return false;

	stock::swap ( work.turned [ 0 ], work.turned [ 1 ] );

	if ( !glows_turn ( drawer, list, work, true ) )
		return false;

	const gpu::texture turned [ POST_PICTURES ] = { work.turned [ 0 ] };

	return post_pass ( drawer, list, drawer.glow_pipelines [ GLOWS_LAY ], chain.levels [ 0 ], chain.widths [ 0 ], chain.heights [ 0 ], false, turned, knobs, "glow lay" );

}