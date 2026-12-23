#include "graphics/exposure/exposure.h"
#include "tools/profiler/marks/marks.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

constinit const char* const graphics::exposure_shader_source =
	"\n"
	"\n"
	"pixel float4 exposure_meter ( post_to_pixel from ) {\n"
	"\tfloat sum = 0.0;\n"
	"\tfor ( int i = 0; i < 4; i++ ) {\n"
	"\t\tfloat2 at = from.uv + post_knobs.a.xy * float2 ( i % 2 == 0 ? -1.0 : 1.0, i < 2 ? -1.0 : 1.0 );\n"
	"\t\tfloat3 light = clamp ( sample ( post_source, post_filter, at ).rgb, float3 ( 0.0 ), float3 ( 65504.0 ) );\n"
	"\t\tsum += log2 ( max ( dot ( light, float3 ( 0.2126, 0.7152, 0.0722 ) ), 0.0009765625 ) );\n"
	"\t}\n"
	"\treturn float4 ( sum * 0.25, 0, 0, 1 );\n"
	"}\n"
	"\n"
	"pixel float4 exposure_settle ( post_to_pixel from ) {\n"
	"\tfloat held [ 64 ];\n"
	"\tfloat sums [ 64 ];\n"
	"\tfor ( int i = 0; i < 64; i++ ) {\n"
	"\t\theld [ i ] = 0.0;\n"
	"\t\tsums [ i ] = 0.0;\n"
	"\t}\n"
	"\tfor ( int y = 0; y < 64; y++ ) {\n"
	"\t\tfor ( int x = 0; x < 64; x++ ) {\n"
	"\t\t\tfloat stops = load ( post_source, int2 ( x, y ), 0 ).r;\n"
	"\t\t\tint box = int ( clamp ( ( stops + 10.0 ) * 2.5, 0.0, 63.0 ) );\n"
	"\t\t\theld [ box ] += 1.0;\n"
	"\t\t\tsums [ box ] += stops;\n"
	"\t\t}\n"
	"\t}\n"
	"\tfloat first = post_knobs.a.x * 4096.0;\n"
	"\tfloat last = post_knobs.a.y * 4096.0;\n"
	"\tfloat passed = 0.0;\n"
	"\tfloat sum = 0.0;\n"
	"\tfor ( int i = 0; i < 64; i++ ) {\n"
	"\t\tfloat inside = max ( min ( passed + held [ i ], last ) - max ( passed, first ), 0.0 );\n"
	"\t\tsum += inside * sums [ i ] / max ( held [ i ], 1.0 );\n"
	"\t\tpassed += held [ i ];\n"
	"\t}\n"
	"\tfloat short = log2 ( 0.18 ) - sum / ( last - first );\n"
	"\tfloat kept = min ( abs ( short ) * post_knobs.b.w, 1.0 ) * ( short > 0.0 ? post_knobs.c.x : post_knobs.c.y );\n"
	"\tfloat wanted = clamp ( short + kept, post_knobs.a.z, post_knobs.a.w );\n"
	"\tif ( post_knobs.b.z > 0.5 )\n"
	"\t\treturn float4 ( wanted, 0, 0, 1 );\n"
	"\tfloat before = load ( post_glow, int2 ( 0, 0 ), 0 ).r;\n"
	"\treturn float4 ( lerp ( wanted, before, wanted > before ? post_knobs.b.x : post_knobs.b.y ), 0, 0, 1 );\n"
	"}\n"
	"\n"
	"pixel float4 exposure_spread ( post_to_pixel from ) {\n"
	"\tfloat own = sample ( post_source, post_filter, from.uv ).r;\n"
	"\tfloat sum = 0.0;\n"
	"\tfloat total = 0.0;\n"
	"\tfor ( int i = 0; i < 48; i++ ) {\n"
	"\t\tfloat far = ( float ( i ) + 0.5 ) / 48.0;\n"
	"\t\tfloat turn = float ( i ) * 2.3999632 + post_knobs.a.z;\n"
	"\t\tfloat near = sample ( post_source, post_filter, from.uv + float2 ( cos ( turn ), sin ( turn ) ) * post_knobs.a.xy * ( sqrt ( far ) * 14.0 ) ).r;\n"
	"\t\tfloat share = exp ( far * -2.0 - ( near - own ) * ( near - own ) );\n"
	"\t\tsum += near * share;\n"
	"\t\ttotal += share;\n"
	"\t}\n"
	"\treturn float4 ( sum / total, 0, 0, 1 );\n"
	"}";

gpu::texture graphics::exposure_picture ( post_drawer& drawer, int32_t width, int32_t height, const char* name ) {

	gpu::texture_desc desc;

	desc.width = width;
	desc.height = height;
	desc.pixels = gpu::format::R32_FLOAT;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = name;

	return gpu::texture_make ( drawer.on, desc );

}

bool graphics::exposure_eye_make ( post_drawer& drawer, exposure_eye& eye ) {

	eye.meter = exposure_picture ( drawer, EXPOSURE_METER_SIDE, EXPOSURE_METER_SIDE, "exposure meter" );

	for ( gpu::texture& one : eye.values )
		one = exposure_picture ( drawer, 1, 1, "exposure" );

	if ( eye.meter.value && eye.values [ 0 ].value && eye.values [ 1 ].value )
		return true;

	exposure_eye_drop ( drawer, eye );

	return false;

}

void graphics::exposure_eye_drop ( post_drawer& drawer, exposure_eye& eye ) {

	gpu::texture_destroy ( drawer.on, eye.meter );
	gpu::texture_destroy ( drawer.on, eye.values [ 0 ] );
	gpu::texture_destroy ( drawer.on, eye.values [ 1 ] );
	eye = exposure_eye ( );

}

void graphics::exposure_settle_knobs ( const exposure_settings& settings, float elapsed, bool jump, float* out ) {

	float low = stock::clamp ( settings.low_share, 0.0f, 0.99f );

	out [ 0 ] = low;
	out [ 1 ] = stock::clamp ( settings.high_share, low + 0.01f, 1.0f );
	out [ 2 ] = settings.least;
	out [ 3 ] = stock::max ( settings.most, settings.least );
	out [ 4 ] = stock::exp ( -elapsed * stock::max ( settings.brighten, 0.0f ) );
	out [ 5 ] = stock::exp ( -elapsed * stock::max ( settings.darken, 0.0f ) );
	out [ 6 ] = jump ? 1.0f : 0.0f;
	out [ 7 ] = 1.0f / settings.span;
	out [ 8 ] = settings.dim;
	out [ 9 ] = settings.bright;

}

bool graphics::exposure_measure ( post_drawer& drawer, gpu::commands list, gpu::texture light, exposure_eye& eye, double time, const exposure_settings& settings ) {

	tools::mark_scope marked ( "exposure", tools::mark_group::PASS );
	bool jump = !eye.settled || time <= 0.0 || time < eye.time;
	int32_t next = 1 - eye.now;
	const gpu::texture seen [ POST_PICTURES ] = { light };
	const gpu::texture metered [ POST_PICTURES ] = { eye.meter, eye.values [ eye.now ] };
	float meter_knobs [ POST_KNOBS ] = { 0.25f / EXPOSURE_METER_SIDE, 0.25f / EXPOSURE_METER_SIDE };
	float settle_knobs [ POST_KNOBS ] = { };

	exposure_settle_knobs ( settings, jump ? 0.0f : static_cast < float > ( time - eye.time ), jump, settle_knobs );

	if ( !post_pass ( drawer, list, drawer.meter_pipeline, eye.meter, EXPOSURE_METER_SIDE, EXPOSURE_METER_SIDE, false, seen, meter_knobs, "exposure meter" ) || !post_pass ( drawer, list, drawer.settle_pipeline, eye.values [ next ], 1, 1, false, metered, settle_knobs, "exposure settle" ) )
		return false;

	eye.now = next;
	eye.time = time;
	eye.settled = true;

	return true;

}

bool graphics::exposure_spread ( post_drawer& drawer, gpu::commands list, gpu::texture light, int32_t width, int32_t height, exposure_around& around ) {

	tools::mark_scope marked ( "local exposure", tools::mark_group::PASS );
	int32_t high = stock::min ( stock::max ( height / 4, 1 ), EXPOSURE_AROUND_HIGH );
	int32_t wide = stock::max ( width * high / height, 1 );

	if ( around.width != wide || around.height != high ) {

		exposure_around_drop ( drawer, around );

		for ( gpu::texture& one : around.pictures )
			one = exposure_picture ( drawer, wide, high, "local exposure" );

		if ( !around.pictures [ 0 ].value || !around.pictures [ 1 ].value ) {

			exposure_around_drop ( drawer, around );

			return false;

		}

		around.width = wide;
		around.height = high;

	}

	const gpu::texture seen [ POST_PICTURES ] = { light };
	const gpu::texture first [ POST_PICTURES ] = { around.pictures [ 0 ] };
	const gpu::texture second [ POST_PICTURES ] = { around.pictures [ 1 ] };
	float across = 1.0f / static_cast < float > ( wide );
	float down = 1.0f / static_cast < float > ( high );
	const float meter_knobs [ POST_KNOBS ] = { across * 0.25f, down * 0.25f };
	const float first_knobs [ POST_KNOBS ] = { across, down };
	const float second_knobs [ POST_KNOBS ] = { across, down, 1.2f };

	return post_pass ( drawer, list, drawer.meter_pipeline, around.pictures [ 0 ], wide, high, false, seen, meter_knobs, "local exposure light" ) && post_pass ( drawer, list, drawer.spread_pipeline, around.pictures [ 1 ], wide, high, false, first, first_knobs, "local exposure spread" ) && post_pass ( drawer, list, drawer.spread_pipeline, around.pictures [ 0 ], wide, high, false, second, second_knobs, "local exposure spread" );

}

void graphics::exposure_around_drop ( post_drawer& drawer, exposure_around& around ) {

	gpu::texture_destroy ( drawer.on, around.pictures [ 0 ] );
	gpu::texture_destroy ( drawer.on, around.pictures [ 1 ] );
	around = exposure_around ( );

}