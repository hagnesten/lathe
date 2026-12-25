#include "graphics/traced/settling/settling.h"
#include "graphics/facings/facings.h"
#include "graphics/meshes/meshes.h"
#include "graphics/shaders/shaders.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::settling_source =
	"[draw] uniform settle_knobs {\n"
	"\tfloat4 right;\n"
	"\tfloat4 up;\n"
	"\tfloat4 deep_by;\n"
	"\tfloat4 view;\n"
	"\tfloat4 size;\n"
	"\tfloat4 before_x;\n"
	"\tfloat4 before_y;\n"
	"\tfloat4 before_w;\n"
	"}\n"
	"\n"
	"[material] texture2d settle_light;\n"
	"[material] texture2d < uint > settle_hits;\n"
	"[material] texture2d settle_gloss;\n"
	"[material] texture2d settle_deep;\n"
	"[material] texture2d settle_before;\n"
	"[material] texture2d settle_kept;\n"
	"[material] texture2d settle_quick;\n"
	"[material] sampler settle_filter;\n"
	"\n"
	"struct settle_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"}\n"
	"\n"
	"struct settle_shown {\n"
	"\tfloat4 light : target0;\n"
	"\tfloat4 kept : target1;\n"
	"\tfloat4 quick : target2;\n"
	"}\n"
	"\n"
	"vertex settle_to_pixel settle_vertex ( uint corner : vertex_index ) {\n"
	"\tsettle_to_pixel out;\n"
	"\tout.position = float4 ( float ( ( corner << 1u ) & 2u ) * 2.0 - 1.0, 1.0 - float ( corner & 2u ) * 2.0, 0, 1 );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"int2 settle_full ( int2 at ) {\n"
	"\treturn min ( at * int ( settle_knobs.size.w ), int2 ( size ( settle_deep ) ) - 1 );\n"
	"}\n"
	"\n"
	"float4 settle_worn ( int2 at ) {\n"
	"\tfloat4 gloss = load ( settle_gloss, settle_full ( at ), 0 );\n"
	"\treturn settle_knobs.size.z > 5.5 && settle_knobs.size.z < 7.5 ? float4 ( gloss.xy, 0.0, gloss.w ) : settle_knobs.size.z > 1.5 ? float4 ( gloss.xy, 1.0, gloss.w ) : gloss;\n"
	"}\n"
	"\n"
	"float4 settle_fresh ( int2 at ) {\n"
	"\tif ( settle_knobs.size.z < 3.5 || settle_knobs.size.z > 7.5 )\n"
	"\t\treturn load ( settle_light, at, 0 );\n"
	"\tuint item = load ( settle_hits, at, 0 ).y;\n"
	"\treturn item == 4294967294u ? float4 ( 0.0 ) : float4 ( float3 ( item == 4294967295u ? 1.0 : 0.0 ), 1.0 );\n"
	"}\n"
	"\n"
	"float settle_away ( int2 at ) {\n"
	"\tfloat4 by = settle_knobs.deep_by;\n"
	"\tfloat depth = load ( settle_deep, settle_full ( at ), 0 ).r;\n"
	"\treturn ( by.x * depth + by.y ) / ( by.z * depth + by.w );\n"
	"}\n"
	"\n"
	"float3 settle_place ( int2 at, float away ) {\n"
	"\tfloat2 on = ( float2 ( settle_full ( at ) ) + 0.5 ) / float2 ( size ( settle_deep ) ) * 2.0 - 1.0;\n"
	"\tfloat2 across = ( float2 ( on.x, -on.y ) - settle_knobs.view.xy ) * float2 ( settle_knobs.right.w, settle_knobs.up.w );\n"
	"\treturn float3 ( across * ( settle_knobs.view.z > 0.5 ? 1.0 : away ), -away );\n"
	"}\n"
	"\n"
	"float3 settle_before_at ( float3 place ) {\n"
	"\tfloat4 spot = float4 ( place, 1.0 );\n"
	"\treturn float3 ( dot ( settle_knobs.before_x, spot ), dot ( settle_knobs.before_y, spot ), dot ( settle_knobs.before_w, spot ) );\n"
	"}\n"
	"\n"
	"float settle_bright ( float3 light ) {\n"
	"\treturn dot ( light, settle_knobs.size.z > 7.5 ? float3 ( 0.33333333 ) : float3 ( 0.2126, 0.7152, 0.0722 ) );\n"
	"}\n"
	"\n"
	"float settle_strewn ( float3 light ) {\n"
	"\tfloat bright = min ( settle_bright ( light ), 100.0 );\n"
	"\treturn bright * bright + 0.00001;\n"
	"}\n"
	"\n"
	"float settle_met ( int2 at ) {\n"
	"\tuint4 hit = load ( settle_hits, at, 0 );\n"
	"\treturn hit.y < 4294967294u ? as_float ( hit.x ) : 100000.0;\n"
	"}\n"
	"\n"
	"pixel settle_shown settle_blend ( settle_to_pixel from ) {\n"
	"\tsettle_shown out;\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tint2 last = int2 ( settle_knobs.size.xy ) - 1;\n"
	"\tfloat4 now = settle_fresh ( at );\n"
	"\tbool moved = now.a > 1.5;\n"
	"\tnow.a = min ( now.a, 1.0 );\n"
	"\tfloat4 gloss = settle_worn ( at );\n"
	"\tfloat away = settle_away ( at );\n"
	"\tout.kept = float4 ( gloss.xyz, away );\n"
	"\tout.light = now;\n"
	"\tout.quick = now;\n"
	"\tif ( now.a <= 0.0 )\n"
	"\t\treturn out;\n"
	"\tout.quick.a = settle_strewn ( now.rgb );\n"
	"\tfloat3 middle = float3 ( 0.0 );\n"
	"\tfloat3 square = float3 ( 0.0 );\n"
	"\tfloat strewn = 0.0;\n"
	"\tfloat count = 0.0;\n"
	"\tfloat met = 0.0;\n"
	"\tfor ( int y = -2; y <= 2; y++ ) {\n"
	"\t\tfor ( int x = -2; x <= 2; x++ ) {\n"
	"\t\t\tint2 there = clamp ( at + int2 ( x, y ), int2 ( 0, 0 ), last );\n"
	"\t\t\tfloat4 one = settle_fresh ( there );\n"
	"\t\t\tif ( one.a <= 0.0 )\n"
	"\t\t\t\tcontinue;\n"
	"\t\t\tmoved = moved || one.a > 1.5;\n"
	"\t\t\tmiddle += one.rgb;\n"
	"\t\t\tsquare += one.rgb * one.rgb;\n"
	"\t\t\tstrewn += settle_strewn ( one.rgb );\n"
	"\t\t\tmet += 1.0 / ( 1.0 + settle_met ( there ) );\n"
	"\t\t\tcount += 1.0;\n"
	"\t\t}\n"
	"\t}\n"
	"\tmiddle /= count;\n"
	"\tsquare /= count;\n"
	"\tfloat reached = count / met - 1.0;\n"
	"\tfloat3 place = settle_place ( at, away );\n"
	"\tfloat3 looks = settle_knobs.view.z > 0.5 ? float3 ( 0.0, 0.0, -1.0 ) : normalize ( place );\n"
	"\tfloat3 was = settle_before_at ( place );\n"
	"\tfloat3 seen = settle_knobs.size.z > 3.5 ? was : settle_before_at ( place + looks * ( reached * ( 1.0 - smoothstep ( 0.1, 0.5, gloss.z ) ) ) );\n"
	"\tif ( fract ( settle_knobs.size.z * 0.5 ) < 0.25 || seen.z <= 0.0 || was.z <= 0.0 || abs ( seen.x ) >= seen.z || abs ( seen.y ) >= seen.z )\n"
	"\t\treturn out;\n"
	"\tfloat2 uv = float2 ( seen.x, -seen.y ) / seen.z * 0.5 + 0.5;\n"
	"\tint2 then = clamp ( int2 ( uv * settle_knobs.size.xy ), int2 ( 0, 0 ), last );\n"
	"\tfloat4 old = sample_level ( settle_before, settle_filter, uv, 0 );\n"
	"\tfloat4 quick = sample_level ( settle_quick, settle_filter, uv, 0 );\n"
	"\tfloat4 kept = load ( settle_kept, then, 0 );\n"
	"\tfloat expected = settle_knobs.view.z > 0.5 ? away : was.z;\n"
	"\tfloat alike = dot ( facing_flat ( gloss.xyz ), facing_flat ( kept.xyz ) );\n"
	"\tif ( old.a < 1.0 || abs ( kept.w - expected ) > expected * 0.05 + 0.05 || alike < 0.9 || abs ( kept.z - gloss.z ) > 0.1 )\n"
	"\t\treturn out;\n"
	"\tfloat turns = min ( old.a + 1.0, 32.0 );\n"
	"\tif ( moved )\n"
	"\t\tturns = lerp ( 1.0, turns, smoothstep ( 0.05, 0.15, gloss.z ) );\n"
	"\tuint new_lamps = settle_knobs.size.z > 7.5 ? uint ( settle_knobs.view.w ) : 0u;\n"
	"\tfloat3 met_now = float3 ( float ( new_lamps & 1u ), float ( ( new_lamps >> 1u ) & 1u ), float ( new_lamps >> 2u ) );\n"
	"\tif ( new_lamps > 0u ) {\n"
	"\t\told.rgb = lerp ( old.rgb, middle, met_now );\n"
	"\t\tquick.rgb = lerp ( quick.rgb, middle, met_now );\n"
	"\t\tturns = min ( turns, 4.0 );\n"
	"\t}\n"
	"\tfloat rough = smoothstep ( 0.05, 0.2, gloss.z );\n"
	"\tfloat share = lerp ( 1.0, 1.0 / min ( turns, 2.5 ), rough );\n"
	"\tfloat3 past = float3 ( 0.0 );\n"
	"\tfloat3 past_square = float3 ( 0.0 );\n"
	"\tfloat past_strewn = 0.0;\n"
	"\tfloat3 long_past = float3 ( 0.0 );\n"
	"\tfloat held = 0.0;\n"
	"\tfor ( int i = 0; i < 25; i++ ) {\n"
	"\t\tint2 there = clamp ( then + int2 ( i % 5 - 2, i / 5 - 2 ) * 2, int2 ( 0, 0 ), last );\n"
	"\t\tfloat4 one = load ( settle_quick, there, 0 );\n"
	"\t\tif ( one.a <= 0.0 )\n"
	"\t\t\tcontinue;\n"
	"\t\tpast += one.rgb;\n"
	"\t\tpast_square += one.rgb * one.rgb;\n"
	"\t\tpast_strewn += one.a;\n"
	"\t\tlong_past += load ( settle_before, there, 0 ).rgb;\n"
	"\t\theld += 1.0;\n"
	"\t}\n"
	"\tif ( held > 0.0 ) {\n"
	"\t\tpast = lerp ( past, middle * held, met_now );\n"
	"\t\tlong_past = lerp ( long_past, middle * held, met_now );\n"
	"\t\tpast_square = lerp ( past_square, square * held, met_now );\n"
	"\t\tfloat bright =settle_bright ( middle );\n"
	"\t\tfloat bright_past = settle_bright ( past / held );\n"
	"\t\tfloat vary = max ( max ( strewn / count - bright * bright, past_strewn / held - bright_past * bright_past ), 0.0 );\n"
	"\t\tfloat changed = clamp ( abs ( bright - bright_past ) / ( sqrt ( vary / count ) * 3.0 + bright_past * 0.05 + 0.0005 ) - 1.0, 0.0, 1.0 );\n"
	"\t\tshare = lerp ( share, 1.0, changed );\n"
	"\t\tturns = lerp ( turns, min ( turns, 4.0 ), changed );\n"
	"\t\tmiddle = lerp ( past / held, middle, share );\n"
	"\t\tsquare = lerp ( past_square / held, square, share );\n"
	"\t\tfloat3 lag = ( past - long_past ) / held;\n"
	"\t\tfloat strays = share / ( ( 2.0 - share ) * held );\n"
	"\t\tfloat sure = abs ( settle_bright ( lag ) ) / ( sqrt ( vary * strays ) + 0.0005 );\n"
	"\t\tif ( settle_knobs.size.z > 1.5 )\n"
	"\t\t\tturns = lerp ( turns, min ( turns, 6.0 ), smoothstep ( 1.5, 3.0, sure ) );\n"
	"\t\telse\n"
	"\t\t\told.rgb = max ( old.rgb + lag * smoothstep ( lerp ( 3.0, 0.7, rough ), lerp ( 5.0, 1.5, rough ), sure ), float3 ( 0.0 ) );\n"
	"\t}\n"
	"\tfloat3 wide = sqrt ( max ( square - middle * middle, float3 ( 0.0 ) ) ) * 1.5 + 0.002;\n"
	"\tfloat3 fresh = now.rgb * min ( ( settle_bright ( middle ) * 32.0 + 0.01 ) / max ( settle_bright ( now.rgb ), 0.0001 ), 1.0 );\n"
	"\tout.quick = float4 ( lerp ( quick.rgb, fresh, share ), lerp ( quick.a, settle_strewn ( fresh ), share ) );\n"
	"\tout.light = float4 ( lerp ( clamp ( old.rgb, middle - wide, middle + wide ), fresh, 1.0 / turns ), turns );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float settle_alike ( int2 there, int2 last, float3 place, float3 n, float3 faced, float4 gloss, float away ) {\n"
	"\tif ( there.x < 0 || there.y < 0 || there.x > last.x || there.y > last.y )\n"
	"\t\treturn -1.0;\n"
	"\tif ( load ( settle_light, there, 0 ).a <= 0.0 )\n"
	"\t\treturn 0.0;\n"
	"\tfloat4 other = settle_worn ( there );\n"
	"\tfloat gap = abs ( dot ( settle_place ( there, settle_away ( there ) ) - place, n ) );\n"
	"\treturn exp ( -gap / ( away * 0.004 + 0.002 ) ) * pow ( max ( dot ( faced, facing_flat ( other.xyz ) ), 0.0 ), 64.0 ) * max ( 1.0 - abs ( other.z - gloss.z ) * 10.0, 0.0 );\n"
	"}\n"
	"\n"
	"float3 settle_lamps_wide ( int2 at, int2 last, float away ) {\n"
	"\tfloat3 sum = float3 ( 0.0 );\n"
	"\tfloat3 count = float3 ( 0.0 );\n"
	"\tfor ( int i = 0; i < 9; i++ ) {\n"
	"\t\tuint4 hit = load ( settle_hits, clamp ( at + int2 ( i % 3 - 1, i / 3 - 1 ) * 2, int2 ( 0, 0 ), last ), 0 );\n"
	"\t\tif ( hit.y >= 4294967294u )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat3 one = float3 ( as_float ( hit.x ), as_float ( hit.z ), as_float ( hit.w ) );\n"
	"\t\tfloat3 known = float3 ( one.x < 0.0 ? 0.0 : 1.0, one.y < 0.0 ? 0.0 : 1.0, one.z < 0.0 ? 0.0 : 1.0 );\n"
	"\t\tsum += one * known;\n"
	"\t\tcount += known;\n"
	"\t}\n"
	"\treturn sum / max ( count, float3 ( 1.0 ) ) * ( 0.25 * settle_knobs.size.y / settle_knobs.up.w / ( settle_knobs.view.z > 0.5 ? 1.0 : away ) );\n"
	"}\n"
	"\n"
	"pixel float4 settle_smooth ( settle_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tint2 last = int2 ( settle_knobs.size.xy ) - 1;\n"
	"\tfloat4 now = load ( settle_light, at, 0 );\n"
	"\tbool thrown = settle_knobs.size.z > 1.5 && settle_knobs.size.z < 3.5;\n"
	"\tbool shade = settle_knobs.size.z > 3.5;\n"
	"\tfloat step = shade ? floor ( settle_knobs.view.w ) : settle_knobs.view.w;\n"
	"\tbool ends = step < ( shade ? 1.5 : 0.4 );\n"
	"\tif ( now.a <= 0.0 )\n"
	"\t\treturn float4 ( 0.0 );\n"
	"\tfloat4 gloss = settle_worn ( at );\n"
	"\tfloat away = settle_away ( at );\n"
	"\tfloat met = 0.0;\n"
	"\tfloat near = 0.0;\n"
	"\tfloat2 cast = float2 ( 0.0 );\n"
	"\tfor ( int i = 0; i < 9; i++ ) {\n"
	"\t\tfloat one = settle_met ( clamp ( at + int2 ( i % 3 - 1, i / 3 - 1 ) * 2, int2 ( 0, 0 ), last ) );\n"
	"\t\tmet += 1.0 / ( 1.0 + one );\n"
	"\t\tnear += 1.0 / ( 0.01 + one );\n"
	"\t\tcast += one < 90000.0 ? float2 ( one, 1.0 ) : float2 ( 0.0 );\n"
	"\t}\n"
	"\tmet = 9.0 / met - 1.0;\n"
	"\tfloat seen = settle_knobs.view.z > 0.5 ? 1.0 : away + met;\n"
	"\tfloat wide = gloss.z * gloss.z * met / max ( seen, 0.01 ) * settle_knobs.size.y * 0.5 / settle_knobs.up.w;\n"
	"\tif ( shade )\n"
	"\t\twide = fract ( settle_knobs.view.w ) * 2.0 * cast.x / max ( cast.y, 1.0 ) / ( settle_knobs.view.z > 0.5 ? 1.0 : away ) * settle_knobs.size.y * 0.5 / settle_knobs.up.w;\n"
	"\telse if ( thrown )\n"
	"\t\twide = min ( wide, 9.0 / near / ( settle_knobs.view.z > 0.5 ? 1.0 : away ) * settle_knobs.size.y * 0.5 / settle_knobs.up.w * 0.5 );\n"
	"\tfloat by = min ( wide * 0.15, 4.0 ) * step * lerp ( 1.0, thrown ? 0.7 : 0.4, clamp ( ( now.a - 1.0 ) / 31.0, 0.0, 1.0 ) );\n"
	"\tif ( thrown && step > 0.9 )\n"
	"\t\tby = max ( by, step );\n"
	"\tfloat3 most = float3 ( 1.0 );\n"
	"\tif ( settle_knobs.size.z > 7.5 ) {\n"
	"\t\tfloat3 each = min ( settle_lamps_wide ( at, last, away ) * 0.15, float3 ( 4.0 ) );\n"
	"\t\tby = max ( max ( each.x, each.y ), each.z ) * step * lerp ( 1.0, 0.4, clamp ( ( now.a - 1.0 ) / 31.0, 0.0, 1.0 ) );\n"
	"\t\tmost = clamp ( float3 ( 2.0 ) - float3 ( by ) / max ( each * 4.0, float3 ( 0.0001 ) ), float3 ( 0.0 ), float3 ( 1.0 ) );\n"
	"\t}\n"
	"\tfloat3 sum = now.rgb;\n"
	"\tfloat3 total = float3 ( 1.0 );\n"
	"\tif ( by >= 0.5 ) {\n"
	"\t\tfloat3 faced = facing_flat ( gloss.xyz );\n"
	"\t\tfloat3 n = float3 ( dot ( faced, settle_knobs.right.xyz ), dot ( faced, settle_knobs.up.xyz ), dot ( faced, cross ( settle_knobs.right.xyz, settle_knobs.up.xyz ) ) );\n"
	"\t\tfloat3 place = settle_place ( at, away );\n"
	"\t\tfor ( int k = 0; k < 4; k++ ) {\n"
	"\t\t\tint2 off = int2 ( k % 3 - 1, k / 3 - 1 );\n"
	"\t\t\tint2 go = int2 ( round ( float2 ( off ) * by ) );\n"
	"\t\t\tfloat share = ( off.x == 0 ? 1.0 : 0.6 ) * ( off.y == 0 ? 1.0 : 0.6 );\n"
	"\t\t\tfloat one = settle_alike ( at + go, last, place, n, faced, gloss, away );\n"
	"\t\t\tfloat two = settle_alike ( at - go, last, place, n, faced, gloss, away );\n"
	"\t\t\tif ( thrown && one >= 0.0 && two >= 0.0 ) {\n"
	"\t\t\t\tfloat both = min ( one, two );\n"
	"\t\t\t\tfloat known = smoothstep ( 2.0, 10.0, now.a ) * 0.8;\n"
	"\t\t\t\tone = lerp ( one, both, known );\n"
	"\t\t\t\ttwo = lerp ( two, both, known );\n"
	"\t\t\t}\n"
	"\t\t\tif ( one > 0.0 )\n"
	"\t\t\t\tsum += load ( settle_light, at + go, 0 ).rgb * most * ( one * share );\n"
	"\t\t\tif ( two > 0.0 )\n"
	"\t\t\t\tsum += load ( settle_light, at - go, 0 ).rgb * most * ( two * share );\n"
	"\t\t\ttotal += most * ( ( max ( one, 0.0 ) + max ( two, 0.0 ) ) * share );\n"
	"\t\t}\n"
	"\t}\n"
	"\tsum /= total;\n"
	"\treturn float4 ( sum, ends ? 1.0 : now.a );\n"
	"}\n";

bool graphics::settling_begin ( settling_drawer& drawer, gpu::device on ) {

	const char* names [ SETTLING_PICTURES + 1 ] = { "settle_light", "settle_hits", "settle_gloss", "settle_deep", "settle_before", "settle_kept", "settle_quick", "settle_filter" };
	shade::result vertex;
	shade::result blend;
	shade::result smooth;
	stock::text source = stock::writer ( ).add ( facings_source ).add ( settling_source ).take ( );

	drawer.on = on;

	if ( !shaders_compile ( source.get ( ), "settle_vertex", vertex, drawer.problem ) || !shaders_compile ( source.get ( ), "settle_blend", blend, drawer.problem ) || !shaders_compile ( source.get ( ), "settle_smooth", smooth, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex.reflect, &blend.reflect };
	gpu::sampler_desc filter;
	gpu::pipeline_desc desc;

	drawer.vertex = shaders_make ( on, vertex );
	drawer.blend = shaders_make ( on, blend );
	drawer.smooth = shaders_make ( on, smooth );
	filter.u = gpu::address::CLAMP;
	filter.v = gpu::address::CLAMP;
	filter.name = "settled mirrors";
	drawer.filter = gpu::sampler_make ( on, filter );

	bool fine = shaders_layouts ( on, stages, 2, drawer.layouts ) && drawer.filter.value;

	for ( int32_t i = 0; i <= SETTLING_PICTURES; i++ )
		drawer.bindings [ i ] = shaders_binding ( blend.reflect, names [ i ] );

	desc.vertex = drawer.vertex;
	desc.pixel = drawer.blend;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = drawer.layouts [ i ];

	desc.draw_data_size = sizeof ( crease_knobs );
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = gpu::format::RGBA16_FLOAT;
	desc.colors [ 1 ] = gpu::format::RGBA32_FLOAT;
	desc.colors [ 2 ] = gpu::format::RGBA16_FLOAT;
	desc.color_count = 3;
	desc.name = "settled mirrors";
	drawer.blend_pipeline = gpu::pipeline_make ( on, desc );
	desc.pixel = drawer.smooth;
	desc.color_count = 1;
	desc.colors [ 1 ] = desc.colors [ 2 ] = gpu::pipeline_desc ( ).colors [ 1 ];
	desc.name = "smooth mirrors";
	drawer.smooth_pipeline = gpu::pipeline_make ( on, desc );
	fine = fine && drawer.blend_pipeline.value && drawer.smooth_pipeline.value;

	if ( !fine )
		drawer.problem = stock::text ( "the pipelines that settle mirrors could not be made" );

	return fine;

}

void graphics::settling_end ( settling_drawer& drawer ) {

	gpu::pipeline_destroy ( drawer.on, drawer.blend_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.smooth_pipeline );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.blend );
	gpu::shader_destroy ( drawer.on, drawer.smooth );
	gpu::sampler_destroy ( drawer.on, drawer.filter );

	for ( gpu::bind_layout one : drawer.layouts )
		gpu::bind_layout_destroy ( drawer.on, one );

	drawer = settling_drawer ( );

}

bool graphics::settling_make ( settling_drawer& drawer, int32_t width, int32_t height, settling_picture& out ) {

	gpu::texture_desc desc;
	bool fine = true;

	desc.width = width;
	desc.height = height;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;

	for ( int32_t i = 0; i < 2; i++ ) {

		desc.pixels = gpu::format::RGBA16_FLOAT;
		desc.name = "settled mirrors";
		out.light [ i ] = gpu::texture_make ( drawer.on, desc );
		desc.name = "quick mirrors";
		out.quick [ i ] = gpu::texture_make ( drawer.on, desc );
		desc.name = "smooth mirrors";
		out.smooth [ i ] = gpu::texture_make ( drawer.on, desc );
		desc.pixels = gpu::format::RGBA32_FLOAT;
		desc.name = "mirrors kept";
		out.kept [ i ] = gpu::texture_make ( drawer.on, desc );
		fine = fine && out.light [ i ].value && out.quick [ i ].value && out.smooth [ i ].value && out.kept [ i ].value;

	}

	if ( !fine )
		settling_drop ( drawer, out );

	return fine;

}

void graphics::settling_drop ( settling_drawer& drawer, settling_picture& which ) {

	for ( int32_t i = 0; i < 2; i++ ) {

		gpu::texture_destroy ( drawer.on, which.light [ i ] );
		gpu::texture_destroy ( drawer.on, which.quick [ i ] );
		gpu::texture_destroy ( drawer.on, which.smooth [ i ] );
		gpu::texture_destroy ( drawer.on, which.kept [ i ] );

	}

	which = settling_picture ( );

}

void graphics::settling_knobs ( const meeting_view& view, const settling_picture& of, const meeting_picture& from, crease_knobs& out ) {

	crease_lens lens;

	creases_lens ( view.view_projection, view.eye, lens );
	creases_before ( of.before, view.light->origin, view.eye, lens, out );
	stock::bytes_copy ( out.right, lens.right, 16 );
	stock::bytes_copy ( out.up, lens.up, 16 );
	stock::bytes_copy ( out.deep_by, lens.deep_by, 16 );
	out.view [ 0 ] = lens.middle [ 0 ];
	out.view [ 1 ] = lens.middle [ 1 ];
	out.view [ 2 ] = lens.ahead [ 3 ];
	out.size [ 0 ] = static_cast < float > ( from.width );
	out.size [ 1 ] = static_cast < float > ( from.height );
	out.size [ 2 ] = ( of.known ? 1.0f : 0.0f ) + ( view.lamps ? 8.0f : view.shade ? ( view.light->sun_wide > 0.0f ? 4.0f : 6.0f ) : view.matte ? 2.0f : 0.0f );
	out.size [ 3 ] = static_cast < float > ( from.step );
	out.view [ 3 ] = static_cast < float > ( view.fresh );

}

bool graphics::settling_draw ( settling_drawer& drawer, gpu::commands list, const meeting_view& view, const meeting_picture& from, uint64_t camera, settling_picture& into ) {

	tools::mark_scope marked ( "settled mirrors", tools::mark_group::PASS );
	crease_knobs knobs;

	into.known = into.known && into.camera == camera;
	settling_knobs ( view, into, from, knobs );

	int32_t next = 1 - into.now;
	const gpu::texture targets [ 3 ] = { into.light [ next ], into.kept [ next ], into.quick [ next ] };
	gpu::texture pictures [ SETTLING_PICTURES ] = { from.light, from.hits, view.gloss, view.surfaces->deep, into.light [ into.now ], into.kept [ into.now ], into.quick [ into.now ] };
	bool fine = settling_pass ( drawer, list, drawer.blend_pipeline, knobs, pictures, targets, 3, "settled mirrors" );

	pictures [ 0 ] = into.light [ next ];

	for ( int32_t i = 0; fine && i < ( view.shade ? SETTLING_SHADE_SMOOTHS : SETTLING_SMOOTHS ); i++ ) {

		knobs.view [ 3 ] = 4.0f / static_cast < float > ( 1 << i ) + ( view.lamps ? 0.25f : view.shade ? stock::min ( view.light->sun_wide * 0.5f, 0.49f ) : 0.0f );
		fine = settling_pass ( drawer, list, drawer.smooth_pipeline, knobs, pictures, &into.smooth [ i % 2 ], 1, "smooth mirrors" );
		pictures [ 0 ] = into.smooth [ i % 2 ];

	}

	into.turn = view.turn + 1;
	into.now = next;
	into.known = fine;
	into.camera = camera;
	stock::bytes_copy ( into.before.view_projection, view.view_projection, 64 );
	stock::bytes_copy ( into.before.origin, view.light->origin, 24 );

	return fine;

}

bool graphics::settling_pass ( settling_drawer& drawer, gpu::commands list, gpu::pipeline with, const crease_knobs& knobs, const gpu::texture* pictures, const gpu::texture* into, int32_t count, const char* name ) {

	gpu::bind_item items [ SETTLING_PICTURES + 1 ];
	gpu::pass_desc pass;

	for ( int32_t i = 0; i < SETTLING_PICTURES; i++ ) {

		items [ i ].slot = drawer.bindings [ i ];
		items [ i ].picture = gpu::texture_view ( drawer.on, pictures [ i ] );

	}

	items [ SETTLING_PICTURES ].slot = drawer.bindings [ SETTLING_PICTURES ];
	items [ SETTLING_PICTURES ].filter = drawer.filter;

	for ( int32_t i = 0; i < count; i++ ) {

		pass.colors [ i ].target = gpu::texture_view ( drawer.on, into [ i ] );
		pass.colors [ i ].load = gpu::load_choice::DISCARD;

	}

	pass.color_count = count;
	pass.width = static_cast < int32_t > ( knobs.size [ 0 ] );
	pass.height = static_cast < int32_t > ( knobs.size [ 1 ] );
	pass.name = name;

	gpu::bind_set set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 2 ], items, SETTLING_PICTURES + 1 );
	bool fine = set.value && gpu::pass_begin ( list, pass );

	if ( fine ) {

		gpu::viewport_set ( list, 0.0f, 0.0f, knobs.size [ 0 ], knobs.size [ 1 ] );
		gpu::scissor_set ( list, 0, 0, pass.width, pass.height );
		fine = gpu::pipeline_set ( list, with ) && gpu::draw_data ( list, &knobs, sizeof ( knobs ) ) && gpu::bind_set_use ( list, 2, set ) && gpu::draw ( list, 3 );
		gpu::pass_end ( list );

	}

	gpu::bind_set_destroy ( drawer.on, set );

	return fine;

}