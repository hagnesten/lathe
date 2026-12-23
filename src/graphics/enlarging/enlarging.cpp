#include "graphics/enlarging/enlarging.h"
#include "graphics/shaders/shaders.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::enlarging_shader_source =
	"\n"
	"\n"
	"float4 enlarging_near ( int2 at ) {\n"
	"\treturn load ( post_source, clamp ( at, int2 ( 0, 0 ), int2 ( post_knobs.a.xy ) - 1 ), 0 );\n"
	"}\n"
	"\n"
	"float enlarging_share ( float2 away, float2 across, float longer ) {\n"
	"\tfloat2 turned = float2 ( dot ( away, across ), dot ( away, float2 ( -across.y, across.x ) ) * longer );\n"
	"\tfloat r = min ( length ( turned ), 2.0 );\n"
	"\tfloat share = r < 1.0 ? ( 1.5 * r - 2.5 ) * r * r + 1.0 : ( ( 2.5 - 0.5 * r ) * r - 4.0 ) * r + 2.0;\n"
	"\tfloat2 left = clamp ( 1.0 - away * away * 0.25, float2 ( 0.0 ), float2 ( 1.0 ) );\n"
	"\treturn share * left.x * left.y;\n"
	"}\n"
	"\n"
	"pixel float4 enlarging_pixel ( post_to_pixel from ) {\n"
	"\tfloat2 at = from.uv * post_knobs.a.xy - 0.5;\n"
	"\tint2 low = int2 ( floor ( at ) );\n"
	"\tfloat2 f = at - floor ( at );\n"
	"\tfloat4 colors [ 16 ];\n"
	"\tfloat light [ 16 ];\n"
	"\tfor ( int i = 0; i < 16; i++ ) {\n"
	"\t\tcolors [ i ] = enlarging_near ( low + int2 ( i % 4 - 1, i / 4 - 1 ) );\n"
	"\t\tlight [ i ] = dot ( colors [ i ].rgb, float3 ( 0.299, 0.587, 0.114 ) );\n"
	"\t}\n"
	"\tfloat3 slopes = float3 ( 0.0 );\n"
	"\tfloat4 mean = float4 ( 0.0 );\n"
	"\tfloat4 least = colors [ 5 ];\n"
	"\tfloat4 most = colors [ 5 ];\n"
	"\tfor ( int k = 0; k < 4; k++ ) {\n"
	"\t\tint spot = 5 + ( k & 1 ) + ( k >> 1 ) * 4;\n"
	"\t\tfloat share = ( ( k & 1 ) == 0 ? 1.0 - f.x : f.x ) * ( k < 2 ? 1.0 - f.y : f.y );\n"
	"\t\tfloat2 slope = float2 ( light [ spot + 1 ] - light [ spot - 1 ], light [ spot + 4 ] - light [ spot - 4 ] );\n"
	"\t\tslopes += float3 ( slope.x * slope.x, slope.x * slope.y, slope.y * slope.y ) * share;\n"
	"\t\tmean += colors [ spot ] * 0.25;\n"
	"\t\tleast = min ( least, colors [ spot ] );\n"
	"\t\tmost = max ( most, colors [ spot ] );\n"
	"\t}\n"
	"\tfloat2 twice = float2 ( slopes.x - slopes.z, slopes.y * 2.0 );\n"
	"\tfloat strong = length ( twice );\n"
	"\tfloat one_way = strong / ( slopes.x + slopes.z + 0.0004 );\n"
	"\tfloat2 across = float2 ( 1.0, 0.0 );\n"
	"\tif ( strong > 0.000001 )\n"
	"\t\tacross = float2 ( sqrt ( max ( 0.5 + 0.5 * twice.x / strong, 0.0 ) ), sqrt ( max ( 0.5 - 0.5 * twice.x / strong, 0.0 ) ) * ( twice.y < 0.0 ? -1.0 : 1.0 ) );\n"
	"\tfloat4 sum = float4 ( 0.0 );\n"
	"\tfloat shares = 0.0;\n"
	"\tfor ( int t = 0; t < 16; t++ ) {\n"
	"\t\tfloat share = enlarging_share ( float2 ( float ( t % 4 - 1 ), float ( t / 4 - 1 ) ) - f, across, 1.0 - 0.6 * one_way );\n"
	"\t\tsum += colors [ t ] * share;\n"
	"\t\tshares += share;\n"
	"\t}\n"
	"\tfloat4 color = sum / shares;\n"
	"\tcolor += ( color - mean ) * post_knobs.a.z;\n"
	"\treturn clamp ( color, least, most );\n"
	"}";

bool graphics::enlarging_begin ( post_drawer& drawer, const char* source, gpu::format picture ) {

	shade::result code;

	if ( !shaders_compile ( source, "enlarging_pixel", code, drawer.problem ) )
		return false;

	drawer.enlarge = shaders_make ( drawer.on, code );
	drawer.enlarge_pipeline = post_pipeline ( drawer, drawer.enlarge, picture, gpu::blend_desc ( ), "enlarge" );

	if ( !drawer.enlarge_pipeline.value )
		drawer.problem = stock::text ( "the pipeline that enlarges a scene drawn small could not be made" );

	return drawer.enlarge_pipeline.value != 0;

}

void graphics::enlarging_end ( post_drawer& drawer ) {

	gpu::pipeline_destroy ( drawer.on, drawer.enlarge_pipeline );
	gpu::shader_destroy ( drawer.on, drawer.enlarge );

}

bool graphics::enlarging_draw ( post_drawer& drawer, gpu::commands list, gpu::texture from, gpu::texture into, float sharp ) {

	tools::mark_scope marked ( "enlarge", tools::mark_group::PASS );
	const gpu::texture_desc* small = gpu::texture_about ( drawer.on, from );
	const gpu::texture_desc* large = gpu::texture_about ( drawer.on, into );
	const gpu::texture pictures [ POST_PICTURES ] = { from };
	float knobs [ POST_KNOBS ] = { };

	knobs [ 0 ] = static_cast < float > ( small->width );
	knobs [ 1 ] = static_cast < float > ( small->height );
	knobs [ 2 ] = sharp;

	return post_pass ( drawer, list, drawer.enlarge_pipeline, into, large->width, large->height, false, pictures, knobs, "enlarge" );

}