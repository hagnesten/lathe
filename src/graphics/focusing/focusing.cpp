#include "graphics/focusing/focusing.h"
#include "graphics/shaders/shaders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::focusing_shader_source =
	"\n"
	"\n"
	"float focusing_radius ( int2 at ) {\n"
	"\tfloat depth = load ( post_glow, int2 ( ( float2 ( at ) + 0.5 ) * post_knobs.d.yz ), 0 ).r;\n"
	"\tfloat4 by = post_knobs.b;\n"
	"\tfloat apart = post_knobs.c.y - ( by.z * depth + by.w ) / ( by.x * depth + by.y );\n"
	"\treturn clamp ( post_knobs.c.x * apart, -post_knobs.c.z, post_knobs.c.z );\n"
	"}\n"
	"\n"
	"int focusing_rings ( float radius ) {\n"
	"\treturn int ( clamp ( ceil ( radius * 0.8 ), 1.0, 6.0 ) );\n"
	"}\n"
	"\n"
	"float focusing_loose ( float radius ) {\n"
	"\treturn clamp ( radius / float ( focusing_rings ( radius ) ) - 1.25, 0.0, 1.0 );\n"
	"}\n"
	"\n"
	"int2 focusing_place ( int2 at, float radius, int ring, int spoke, out float away ) {\n"
	"\tfloat gap = radius / float ( focusing_rings ( radius ) );\n"
	"\tfloat loose = focusing_loose ( radius );\n"
	"\tfloat turn = ( float ( ( ( ( at.x + at.y ) & 3 ) << 2 ) + ( at.x & 3 ) ) * 0.0625 - 0.46875 ) * loose;\n"
	"\taway = ( float ( ring ) + ( float ( ( at.y - at.x ) & 3 ) * 0.25 - 0.375 ) * loose ) * gap;\n"
	"\tfloat angle = ( float ( spoke ) + turn ) * 0.78539816 / float ( ring );\n"
	"\tfloat shape = 1.0;\n"
	"\tif ( post_knobs.d.x > 2.5 ) {\n"
	"\t\tfloat part = 6.28318531 / post_knobs.d.x;\n"
	"\t\tfloat within = angle + part - part * floor ( ( angle + part ) / part );\n"
	"\t\tshape = cos ( part * 0.5 ) / cos ( within - part * 0.5 );\n"
	"\t}\n"
	"\tfloat2 there = float2 ( at ) + 0.5 + float2 ( sin ( angle ), -cos ( angle ) ) * ( away * shape );\n"
	"\treturn clamp ( int2 ( floor ( there ) ), int2 ( 0, 0 ), int2 ( post_knobs.a.zw ) - 1 );\n"
	"}\n"
	"\n"
	"pixel float4 focusing_halve ( post_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy ) * 2;\n"
	"\tint2 last = int2 ( post_knobs.a.xy ) - 1;\n"
	"\tfloat radii [ 4 ];\n"
	"\tfloat nearest = post_knobs.c.z;\n"
	"\tfor ( int i = 0; i < 4; i++ ) {\n"
	"\t\tradii [ i ] = focusing_radius ( min ( at + int2 ( i & 1, i >> 1 ), last ) );\n"
	"\t\tnearest = min ( nearest, radii [ i ] );\n"
	"\t}\n"
	"\tfloat4 sum = float4 ( 0.0 );\n"
	"\tfor ( int i = 0; i < 4; i++ )\n"
	"\t\tsum += float4 ( load ( post_source, min ( at + int2 ( i & 1, i >> 1 ), last ), 0 ).rgb, 1.0 ) * clamp ( 2.0 - radii [ i ] + nearest, 0.0, 1.0 );\n"
	"\treturn float4 ( sum.rgb / sum.a, nearest * 0.5 );\n"
	"}\n"
	"\n"
	"pixel float4 focusing_reach ( post_to_pixel from ) {\n"
	"\tint tile = int ( post_knobs.c.w );\n"
	"\tint2 at = int2 ( from.position.xy ) * tile;\n"
	"\tint2 last = int2 ( post_knobs.a.zw ) - 1;\n"
	"\tfloat nearest = 0.0;\n"
	"\tfor ( int y = 0; y < tile; y++ )\n"
	"\t\tfor ( int x = 0; x < tile; x++ )\n"
	"\t\t\tnearest = min ( nearest, load ( post_source, min ( at + int2 ( x, y ), last ), 0 ).a );\n"
	"\treturn float4 ( -nearest );\n"
	"}\n"
	"\n"
	"pixel float4 focusing_around ( post_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tint2 last = int2 ( ceil ( post_knobs.a.zw / post_knobs.c.w ) ) - 1;\n"
	"\tfloat widest = 0.0;\n"
	"\tfor ( int y = -5; y <= 5; y++ )\n"
	"\t\tfor ( int x = -5; x <= 5; x++ ) {\n"
	"\t\t\tint2 there = at + int2 ( x, y );\n"
	"\t\t\tif ( there.x < 0 || there.y < 0 || there.x > last.x || there.y > last.y )\n"
	"\t\t\t\tcontinue;\n"
	"\t\t\tfloat met = load ( post_source, there, 0 ).r;\n"
	"\t\t\tfloat2 gap = max ( abs ( float2 ( float ( x ), float ( y ) ) ) - 1.0, float2 ( 0.0 ) ) * post_knobs.c.w;\n"
	"\t\t\tif ( met + 1.0 >= length ( gap ) )\n"
	"\t\t\t\twidest = max ( widest, met );\n"
	"\t\t}\n"
	"\treturn float4 ( widest );\n"
	"}\n"
	"\n"
	"pixel float4 focusing_behind ( post_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tfloat4 own = load ( post_source, at, 0 );\n"
	"\tbool hidden = own.a < -0.25;\n"
	"\tif ( abs ( own.a ) <= 0.25 )\n"
	"\t\treturn float4 ( 0.0 );\n"
	"\tfloat radius = hidden ? load ( post_glow, at / int ( post_knobs.c.w ), 0 ).r : own.a;\n"
	"\tfloat4 sum = float4 ( own.rgb, 1.0 ) * ( hidden ? 0.0 : 1.0 / ( ( own.a + 0.5 ) * ( own.a + 0.5 ) ) );\n"
	"\tradius += 0.5;\n"
	"\tint rings = focusing_rings ( radius );\n"
	"\tfor ( int ring = 1; ring <= rings; ring++ )\n"
	"\t\tfor ( int spoke = 0; spoke < ring * 8; spoke++ ) {\n"
	"\t\t\tfloat away;\n"
	"\t\t\tint2 there = focusing_place ( at, radius, ring, spoke, away );\n"
	"\t\t\tfloat4 one = load ( post_source, there, 0 );\n"
	"\t\t\tfloat wide = min ( one.a, own.a );\n"
	"\t\t\tfloat share = hidden && one.a > own.a + 1.0 && one.a > -0.25 ? 1.0 : 0.0;\n"
	"\t\t\tif ( !hidden && wide > 0.0 )\n"
	"\t\t\t\tshare = clamp ( wide - away + 1.0, 0.0, 1.0 ) / ( ( wide + 0.5 ) * ( wide + 0.5 ) );\n"
	"\t\t\tsum += float4 ( one.rgb, 1.0 ) * share;\n"
	"\t\t}\n"
	"\tif ( sum.a <= 0.0 )\n"
	"\t\treturn float4 ( 0.0 );\n"
	"\treturn float4 ( sum.rgb / sum.a, 1.0 );\n"
	"}\n"
	"\n"
	"pixel float4 focusing_before ( post_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tfloat radius = load ( post_glow, at / int ( post_knobs.c.w ), 0 ).r;\n"
	"\tif ( radius <= 0.25 )\n"
	"\t\treturn float4 ( 0.0 );\n"
	"\tradius += 0.5;\n"
	"\tint rings = focusing_rings ( radius );\n"
	"\tfloat gap = radius / float ( rings );\n"
	"\tfloat4 sum = float4 ( 0.0 );\n"
	"\tfor ( int ring = 0; ring <= rings; ring++ )\n"
	"\t\tfor ( int spoke = 0; spoke < max ( ring * 8, 1 ); spoke++ ) {\n"
	"\t\t\tfloat away = 0.0;\n"
	"\t\t\tint2 there = at;\n"
	"\t\t\tif ( ring > 0 )\n"
	"\t\t\t\tthere = focusing_place ( at, radius, ring, spoke, away );\n"
	"\t\t\tfloat4 one = load ( post_source, there, 0 );\n"
	"\t\t\tif ( one.a < -0.25 )\n"
	"\t\t\t\tsum += float4 ( one.rgb, 1.0 ) * ( clamp ( 1.0 - one.a - away, 0.0, 1.0 ) / ( ( 0.5 - one.a ) * ( 0.5 - one.a ) ) );\n"
	"\t\t}\n"
	"\tsum *= gap * gap * 0.25;\n"
	"\treturn sum / max ( sum.a, 1.0 );\n"
	"}\n"
	"\n"
	"pixel float4 focusing_mix ( post_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tfloat4 own = load ( post_source, at, 0 );\n"
	"\tfloat radius = focusing_radius ( at );\n"
	"\tfloat around = load ( post_grading, at / ( 2 * int ( post_knobs.c.w ) ), 0 ).r;\n"
	"\tfloat2 texel = 1.0 / post_knobs.a.zw;\n"
	"\tfloat2 middle = from.position.xy * 0.5 * texel;\n"
	"\tfloat2 loose = float2 ( focusing_loose ( ( radius > 0.0 ? radius * 0.5 : around ) + 0.5 ), focusing_loose ( around + 0.5 ) );\n"
	"\tfloat4 behind = float4 ( 0.0 );\n"
	"\tfloat4 before = float4 ( 0.0 );\n"
	"\tfor ( int i = 0; i < 16; i++ ) {\n"
	"\t\tfloat2 step = ( float2 ( float ( i & 3 ), float ( i >> 2 ) ) - 1.5 ) * texel;\n"
	"\t\tbehind += sample_level ( post_eye, post_filter, middle + step * max ( loose.x, 0.35 ), 0 );\n"
	"\t\tbefore += sample_level ( post_around, post_filter, middle + step * max ( loose.y, 0.35 ), 0 ) * 0.0625;\n"
	"\t}\n"
	"\tfloat3 seen = own.rgb;\n"
	"\tif ( behind.a > 0.0 )\n"
	"\t\tseen = lerp ( seen, behind.rgb / behind.a, clamp ( abs ( radius ) - 0.5, 0.0, 1.0 ) );\n"
	"\treturn float4 ( seen * ( 1.0 - before.a ) + before.rgb, own.a );\n"
	"}";

bool graphics::focusing_begin ( post_drawer& drawer, const char* source ) {

	const char* names [ POST_FOCUS_PASSES ] = { "focusing_halve", "focusing_reach", "focusing_around", "focusing_behind", "focusing_before", "focusing_mix" };

	for ( int32_t i = 0; i < POST_FOCUS_PASSES; i++ ) {

		shade::result code;
		bool number = i == 1 || i == 2;

		if ( !shaders_compile ( source, names [ i ], code, drawer.problem ) )
			return false;

		drawer.focus_shaders [ i ] = shaders_make ( drawer.on, code );
		drawer.focus_pipelines [ i ] = post_pipeline ( drawer, drawer.focus_shaders [ i ], number ? gpu::format::R32_FLOAT : drawer.light, gpu::blend_desc ( ), names [ i ] );

		if ( drawer.focus_pipelines [ i ].value )
			continue;

		drawer.problem = stock::text ( "the pipelines that put a camera in focus could not be made" );

		return false;

	}

	return true;

}

void graphics::focusing_end ( post_drawer& drawer ) {

	for ( int32_t i = 0; i < POST_FOCUS_PASSES; i++ ) {

		gpu::pipeline_destroy ( drawer.on, drawer.focus_pipelines [ i ] );
		gpu::shader_destroy ( drawer.on, drawer.focus_shaders [ i ] );

	}

}

float graphics::focusing_scale ( float field_y, float aperture, float distance ) {

	float half = field_y * stock::pi_float / 360.0f;
	float length = FOCUSING_FILM_HIGH * 0.5f * stock::cos ( half ) / stock::sin ( half );

	return length * length * distance / ( aperture * stock::max ( distance - length, 0.001f ) * FOCUSING_FILM_HIGH * 2.0f );

}

bool graphics::focusing_make ( post_drawer& drawer, int32_t width, int32_t height, focus_picture& out ) {

	int32_t wide = ( width + 1 ) / 2;
	int32_t high = ( height + 1 ) / 2;

	out.width = width;
	out.height = height;
	out.tile = ( high + FOCUSING_TILES_HIGH - 1 ) / FOCUSING_TILES_HIGH;

	gpu::texture* all [ 6 ] = { &out.halves, &out.reach, &out.around, &out.behind, &out.before, &out.light };
	const char* names [ 6 ] = { "focus halves", "focus reach", "focus around", "focus behind", "focus before", "focused" };
	bool fine = true;

	for ( int32_t i = 0; i < 6; i++ ) {

		gpu::texture_desc desc;
		bool number = i == 1 || i == 2;

		desc.width = i == 5 ? width : ( number ? ( wide + out.tile - 1 ) / out.tile : wide );
		desc.height = i == 5 ? height : ( number ? ( high + out.tile - 1 ) / out.tile : high );
		desc.pixels = number ? gpu::format::R32_FLOAT : drawer.light;
		desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
		desc.name = names [ i ];
		*all [ i ] = gpu::texture_make ( drawer.on, desc );
		fine = fine && all [ i ]->value;

	}

	if ( !fine )
		focusing_drop ( drawer, out );

	return fine;

}

void graphics::focusing_drop ( post_drawer& drawer, focus_picture& which ) {

	const gpu::texture all [ 6 ] = { which.halves, which.reach, which.around, which.behind, which.before, which.light };

	for ( gpu::texture one : all )
		gpu::texture_destroy ( drawer.on, one );

	which = focus_picture ( );

}

bool graphics::focusing_draw ( post_drawer& drawer, gpu::commands list, gpu::texture light, const crease_picture& surfaces, const float* view_projection, const float* eye, const focus_settings& settings, focus_picture& into ) {

	tools::mark_scope marked ( "focus", tools::mark_group::PASS );
	float high = static_cast < float > ( into.height );
	float knobs [ POST_KNOBS ] = { };
	int32_t wide = ( into.width + 1 ) / 2;
	int32_t tall = ( into.height + 1 ) / 2;
	int32_t across = ( wide + into.tile - 1 ) / into.tile;
	int32_t down = ( tall + into.tile - 1 ) / into.tile;
	crease_lens lens;

	creases_lens ( view_projection, eye, lens );
	knobs [ 0 ] = static_cast < float > ( into.width );
	knobs [ 1 ] = high;
	knobs [ 2 ] = static_cast < float > ( wide );
	knobs [ 3 ] = static_cast < float > ( tall );

	for ( int32_t i = 0; i < 4; i++ )
		knobs [ 4 + i ] = lens.deep_by [ i ];

	knobs [ 8 ] = settings.scale * high;
	knobs [ 9 ] = 1.0f / settings.distance;
	knobs [ 10 ] = settings.most * high;
	knobs [ 11 ] = static_cast < float > ( into.tile );
	knobs [ 12 ] = static_cast < float > ( settings.blades );
	knobs [ 13 ] = static_cast < float > ( surfaces.width ) / static_cast < float > ( into.width );
	knobs [ 14 ] = static_cast < float > ( surfaces.height ) / high;

	const gpu::texture seen [ POST_PICTURES ] = { light, surfaces.deep };
	const gpu::texture halved [ POST_PICTURES ] = { into.halves };
	const gpu::texture reached [ POST_PICTURES ] = { into.reach };
	const gpu::texture gathered [ POST_PICTURES ] = { into.halves, into.around };
	const gpu::texture mixed [ POST_PICTURES ] = { light, surfaces.deep, into.behind, into.before, into.around };

	return post_pass ( drawer, list, drawer.focus_pipelines [ 0 ], into.halves, wide, tall, false, seen, knobs, "focus halves" )
		&& post_pass ( drawer, list, drawer.focus_pipelines [ 1 ], into.reach, across, down, false, halved, knobs, "focus reach" )
		&& post_pass ( drawer, list, drawer.focus_pipelines [ 2 ], into.around, across, down, false, reached, knobs, "focus around" )
		&& post_pass ( drawer, list, drawer.focus_pipelines [ 3 ], into.behind, wide, tall, false, gathered, knobs, "focus behind" )
		&& post_pass ( drawer, list, drawer.focus_pipelines [ 4 ], into.before, wide, tall, false, gathered, knobs, "focus before" )
		&& post_pass ( drawer, list, drawer.focus_pipelines [ 5 ], into.light, into.width, into.height, false, mixed, knobs, "focused" );

}