#include "graphics/lobes/lobes.h"
#include "graphics/reflections/reflections.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/vectors/vectors.h"

constinit const char* const graphics::lobes_plain_source =
	"float lobes_open ( surface made, float behind, float texel, float facing ) {\n"
	"\treturn behind > 0.0 ? 0.0 : 1.0;\n"
	"}\n"
	"\n"
	"surface lobes_widen ( surface made, float turning ) {\n"
	"\treturn made;\n"
	"}\n"
	"\n"
	"float lobes_lit ( surface made, float facing ) {\n"
	"\treturn facing;\n"
	"}\n"
	"\n"
	"float3 lobes_bounce ( surface made, float3 n, float3 along, float3 v, float rough ) {\n"
	"\treturn reflect ( -v, n );\n"
	"}\n"
	"\n"
	"float3 lobes_shade ( surface made, surface_place at, float3 n, float3 smooth, float3 along, float3 v, float3 l, float3 base, float metal, float rough, float3 again, float3 light, float open ) {\n"
	"\treturn mesh_shade ( n, v, l, base, metal, rough, again ) * ( light * open );\n"
	"}\n"
	"\n"
	"float3 lobes_sky ( surface made, float3 world, float3 usual, float3 n, float3 smooth, float3 v, float3 base ) {\n"
	"\treturn usual;\n"
	"}\n"
	"\n"
	"float3 lobes_panel ( surface made, surface_place at, float3 usual, float3 n, float3 smooth, float3 v, float3 base, float3 middle, float3 across, float3 up, bool curved, float3 matte, float3 light, float open ) {\n"
	"\treturn usual * ( light * open );\n"
	"}\n"
	"\n"
	"float lobes_passes ( surface made ) {\n"
	"\treturn 0.0;\n"
	"}\n"
	"\n"
	"float3 lobes_behind ( surface made, float3 world, float3 n, float3 v, float rough ) {\n"
	"\treturn float3 ( 0.0 );\n"
	"}\n"
	"\n";

constinit const char* const graphics::lobes_shared_source =
	"surface lobes_widen ( surface made, float turning ) {\n"
	"\tsurface wide = made;\n"
	"\tfloat rough = clamp ( made.coat_rough, 0.04, 1.0 );\n"
	"\twide.coat_rough = min ( pow ( rough * rough * rough * rough + min ( turning * 0.5, 0.18 ), 0.25 ), 1.0 );\n"
	"\treturn wide;\n"
	"}\n"
	"\n"
	"float3 lobes_across ( surface made, float3 n, float3 along ) {\n"
	"\tfloat3 t = normalize ( along - n * dot ( n, along ) );\n"
	"\tfloat turn = made.stretch_turn * 6.2831853;\n"
	"\treturn t * cos ( turn ) + cross ( n, t ) * sin ( turn );\n"
	"}\n"
	"\n"
	"float3 lobes_bounce ( surface made, float3 n, float3 along, float3 v, float rough ) {\n"
	"\tif ( made.stretch == 0.0 )\n"
	"\t\treturn reflect ( -v, n );\n"
	"\tfloat3 x = lobes_across ( made, n, along );\n"
	"\tfloat3 streak = made.stretch > 0.0 ? cross ( n, x ) : x;\n"
	"\tfloat3 bent = cross ( cross ( streak, v ), streak );\n"
	"\treturn reflect ( -v, normalize ( lerp ( n, bent, abs ( made.stretch ) * saturate ( rough * 5.0 ) ) ) );\n"
	"}\n"
	"\n"
	"float lobes_most ( float3 of ) {\n"
	"\treturn max ( of.r, max ( of.g, of.b ) );\n"
	"}\n"
	"\n"
	"float lobes_cloth_share ( surface made, float nv ) {\n"
	"\treturn mesh_answer ( nv, 67.0 + clamp ( made.cloth_rough, 0.0, 1.0 ) * 32.0 ).r;\n"
	"}\n"
	"\n"
	"float2 lobes_coat_share ( surface made, float3 smooth, float3 v ) {\n"
	"\treturn mesh_answer ( max ( dot ( smooth, v ), 0.0 ), clamp ( made.coat_rough, 0.0, 1.0 ) * 32.0 ).rg;\n"
	"}\n"
	"\n"
	"float3 lobes_sky ( surface made, float3 world, float3 usual, float3 n, float3 smooth, float3 v, float3 base ) {\n"
	"\tfloat3 color = usual + base * made.through * ( 1.0 - clamp ( made.metal, 0.0, 1.0 ) ) * mesh_around_lit ( world, -n );\n"
	"\tif ( lobes_most ( made.cloth ) > 0.0 ) {\n"
	"\t\tfloat share = lobes_cloth_share ( made, max ( dot ( n, v ), 0.0 ) );\n"
	"\t\tcolor = color * ( 1.0 - lobes_most ( made.cloth ) * share ) + made.cloth * share * mesh_around_lit ( world, n );\n"
	"\t}\n"
	"\tif ( made.coat > 0.0 ) {\n"
	"\t\tfloat2 strength = lobes_coat_share ( made, smooth, v );\n"
	"\t\tfloat share = ( 0.04 * strength.x + strength.y ) * made.coat;\n"
	"\t\tcolor = color * ( 1.0 - share ) + share * mesh_around_seen ( world, smooth, reflect ( -v, smooth ), clamp ( made.coat_rough, 0.04, 1.0 ) );\n"
	"\t}\n"
	"\treturn color;\n"
	"}\n"
	"\n"
	"float lobes_passes ( surface made ) {\n"
	"\treturn clamp ( made.glass, 0.0, 1.0 ) * ( 1.0 - clamp ( made.metal, 0.0, 1.0 ) );\n"
	"}\n"
	"\n"
	"float3 lobes_behind ( surface made, float3 world, float3 n, float3 v, float rough ) {\n"
	"\tfloat3 inside = refract ( -v, n, 1.0 / max ( made.bend, 1.0 ) );\n"
	"\tfloat high = mesh_lamps [ 28u ].w;\n"
	"\tif ( high <= 0.0 )\n"
	"\t\treturn mesh_around_seen ( world, n, inside, rough );\n"
	"\tfloat4 out = mesh_camera.view_projection * float4 ( world + inside * made.thick, 1 );\n"
	"\tfloat2 at = clamp ( out.xy / out.w * float2 ( 0.5, -0.5 ) + 0.5, 0.001, 0.999 );\n"
	"\treturn sample_level ( mesh_behind, mesh_sky_filter, at, max ( log2 ( rough * rough * high * 0.5 ), 0.0 ) ).rgb;\n"
	"}\n"
	"\n";

constinit const char* const graphics::lobes_full_source =
	"float lobes_open ( surface made, float behind, float texel, float facing ) {\n"
	"\tif ( dot ( made.soft + made.through, float3 ( 1.0 ) ) <= 0.0 )\n"
	"\t\treturn behind > 0.0 ? 0.0 : 1.0;\n"
	"\tfloat deep = max ( behind - texel * 2.0, 0.0 );\n"
	"\tfloat left = exp ( -deep / max ( made.soft_depth, 0.0001 ) );\n"
	"\tfloat same = deep < ( made.soft_depth + texel ) * 8.0 ? 1.0 : 0.0;\n"
	"\treturn facing < 0.0 ? lerp ( same, left, saturate ( -facing * 4.0 ) ) : left;\n"
	"}\n"
	"\n"
	"float lobes_lit ( surface made, float facing ) {\n"
	"\treturn dot ( made.soft + made.through, float3 ( 1.0 ) ) > 0.0 ? 1.0 : facing;\n"
	"}\n"
	"\n"
	"float3 lobes_shade ( surface made, surface_place at, float3 n, float3 smooth, float3 along, float3 v, float3 l, float3 base, float metal, float rough, float3 again, float3 light, float open ) {\n"
	"\tfloat3 h = dot ( l + v, l + v ) > 0.000001 ? normalize ( l + v ) : n;\n"
	"\tfloat facing = dot ( n, l );\n"
	"\tfloat nl = max ( facing, 0.0 );\n"
	"\tfloat nv = max ( dot ( n, v ), 0.0001 );\n"
	"\tfloat nh = max ( dot ( n, h ), 0.0 );\n"
	"\tfloat vh = max ( dot ( v, h ), 0.0 );\n"
	"\tfloat edge = pow ( 1.0 - vh, 5.0 );\n"
	"\tfloat a = max ( rough * rough, 0.002 );\n"
	"\tfloat3 x = lobes_across ( made, n, along );\n"
	"\tfloat3 y = cross ( n, x );\n"
	"\tfloat wide = max ( a * ( 1.0 + made.stretch ), 0.002 );\n"
	"\tfloat high = max ( a * ( 1.0 - made.stretch ), 0.002 );\n"
	"\tfloat3 slope = float3 ( dot ( x, h ) / wide, dot ( y, h ) / high, nh );\n"
	"\tfloat steep = dot ( slope, slope );\n"
	"\tfloat spread = 1.0 / ( 3.14159265 * wide * high * steep * steep );\n"
	"\tfloat seen = length ( float3 ( wide * dot ( x, v ), high * dot ( y, v ), nv ) );\n"
	"\tfloat sent = length ( float3 ( wide * dot ( x, l ), high * dot ( y, l ), nl ) );\n"
	"\tfloat clear = 0.5 / max ( nl * seen + nv * sent, 0.00001 );\n"
	"\tfloat3 f0 = lerp ( float3 ( 0.04 ), base, metal );\n"
	"\tfloat3 fresnel = f0 + ( float3 ( 1.0 ) - f0 ) * edge;\n"
	"\tfloat3 around = ( float3 ( 1.0 ) + made.soft ) * ( float3 ( 1.0 ) + made.soft );\n"
	"\tfloat3 front = float3 ( nl ) / around;\n"
	"\tfloat3 inside = max ( float3 ( facing ) + made.soft, float3 ( 0.0 ) ) / around - front + made.through * max ( -facing, 0.0 );\n"
	"\tfloat3 color = ( ( float3 ( 1.0 ) - fresnel ) * front + ( float3 ( 1.0 ) - f0 ) * inside ) * ( 1.0 - metal ) * base;\n"
	"\tcolor += fresnel * again * ( spread * clear * 3.14159265 * nl );\n"
	"\tif ( lobes_most ( made.cloth ) > 0.0 ) {\n"
	"\t\tfloat fuzz = 1.0 / max ( made.cloth_rough * made.cloth_rough, 0.005 );\n"
	"\t\tfloat sine = sqrt ( max ( 1.0 - nh * nh, 0.0 ) );\n"
	"\t\tfloat lint = ( 2.0 + fuzz ) * pow ( sine, fuzz ) * 0.125 / max ( nl + nv - nl * nv, 0.0001 );\n"
	"\t\tcolor = color * ( 1.0 - lobes_most ( made.cloth ) * lobes_cloth_share ( made, nv ) ) + made.cloth * ( lint * nl );\n"
	"\t}\n"
	"\tif ( made.coat > 0.0 ) {\n"
	"\t\tfloat cl = max ( dot ( smooth, l ), 0.0 );\n"
	"\t\tfloat cv = max ( dot ( smooth, v ), 0.0001 );\n"
	"\t\tfloat ch = max ( dot ( smooth, h ), 0.0 );\n"
	"\t\tfloat c = max ( made.coat_rough * made.coat_rough, 0.002 );\n"
	"\t\tfloat c2 = c * c;\n"
	"\t\tfloat d = ch * ch * ( c2 - 1.0 ) + 1.0;\n"
	"\t\tfloat share = ( 0.04 + 0.96 * edge ) * made.coat;\n"
	"\t\tfloat gloss = c2 / ( d * d ) * 0.5 / max ( cl * sqrt ( cv * cv * ( 1.0 - c2 ) + c2 ) + cv * sqrt ( cl * cl * ( 1.0 - c2 ) + c2 ), 0.00001 );\n"
	"\t\tcolor = color * ( 1.0 - share ) + float3 ( share * gloss * cl );\n"
	"\t}\n"
	"\treturn color * ( light * open );\n"
	"}\n"
	"\n"
	"float3 lobes_panel ( surface made, surface_place at, float3 usual, float3 n, float3 smooth, float3 v, float3 base, float3 middle, float3 across, float3 up, bool curved, float3 matte, float3 light, float open ) {\n"
	"\tfloat3 color = usual;\n"
	"\tif ( lobes_most ( made.through ) > 0.0 )\n"
	"\t\tcolor += base * made.through * ( 1.0 - clamp ( made.metal, 0.0, 1.0 ) ) * panel_light ( -n, v, float4 ( 1.0, 0.0, 0.0, 1.0 ), middle, across, up, curved ).x * matte;\n"
	"\tif ( lobes_most ( made.cloth ) > 0.0 ) {\n"
	"\t\tfloat share = lobes_cloth_share ( made, max ( dot ( n, v ), 0.0 ) );\n"
	"\t\tcolor = color * ( 1.0 - lobes_most ( made.cloth ) * share ) + made.cloth * share * panel_light ( n, v, float4 ( 1.0, 0.0, 0.0, 1.0 ), middle, across, up, curved ).x * matte;\n"
	"\t}\n"
	"\tif ( made.coat > 0.0 ) {\n"
	"\t\tfloat2 strength = lobes_coat_share ( made, smooth, v );\n"
	"\t\tfloat share = ( 0.04 * strength.x + strength.y ) * made.coat;\n"
	"\t\tfloat4 lobe = mesh_answer ( sqrt ( 1.0 - clamp ( dot ( smooth, v ), 0.0, 1.0 ) ), 34.0 + clamp ( made.coat_rough, 0.04, 1.0 ) * 32.0 );\n"
	"\t\tcolor = color * ( 1.0 - share ) + float3 ( share * panel_light ( smooth, v, lobe, middle, across, up, curved ).y ) * matte;\n"
	"\t}\n"
	"\treturn color * ( light * open );\n"
	"}\n"
	"\n";

constinit const char* const graphics::lobes_own_source =
	"float lobes_open ( surface made, float behind, float texel, float facing ) {\n"
	"\treturn behind > 0.0 ? 0.0 : 1.0;\n"
	"}\n"
	"\n"
	"float lobes_lit ( surface made, float facing ) {\n"
	"\treturn facing;\n"
	"}\n"
	"\n"
	"float3 lobes_shade ( surface made, surface_place at, float3 n, float3 smooth, float3 along, float3 v, float3 l, float3 base, float metal, float rough, float3 again, float3 light, float open ) {\n"
	"\tlight_ray ray;\n"
	"\tray.normal = n;\n"
	"\tray.toward_light = l;\n"
	"\tray.toward_eye = v;\n"
	"\tray.color = light;\n"
	"\tray.open = dot ( n, l ) > 0.0 ? open : 0.0;\n"
	"\treturn respond ( made, at, ray );\n"
	"}\n"
	"\n"
	"float3 lobes_panel ( surface made, surface_place at, float3 usual, float3 n, float3 smooth, float3 v, float3 base, float3 middle, float3 across, float3 up, bool curved, float3 matte, float3 light, float open ) {\n"
	"\tfloat3 l = normalize ( middle );\n"
	"\tfloat3 whole = light * matte * panel_light ( l, v, float4 ( 1.0, 0.0, 0.0, 1.0 ), middle, across, up, curved ).x;\n"
	"\treturn lobes_shade ( made, at, n, smooth, smooth, v, l, base, 0.0, 1.0, float3 ( 1.0 ), whole, open );\n"
	"}\n"
	"\n";
float graphics::lobes_cloth_strength ( float facing, float rough ) {

	float fuzz = 1.0f / stock::max ( rough * rough, LOBES_LEAST_FUZZ );
	float up = stock::max ( facing, 0.0001f );
	stock::vector3 seen = { stock::sqrt ( 1.0f - up * up ), 0.0f, up };
	float sum = 0.0f;

	for ( int32_t i = 0; i < LOBES_SAMPLES; i++ ) {

		stock::vector2 at = reflections_spread_point ( i, LOBES_SAMPLES );
		float out = stock::pow ( at.x, 1.0f / ( 2.0f + fuzz ) );
		float rise = stock::sqrt ( stock::max ( 1.0f - out * out, 0.0f ) );
		float along = seen.x * out * stock::cos ( at.y * 2.0f * stock::pi_float ) + up * rise;
		float light = 2.0f * along * rise - up;

		if ( light > 0.0f && along > 0.0f )
			sum += along * light / ( stock::max ( rise, 0.0001f ) * ( light + up - light * up ) );

	}

	return stock::min ( sum / static_cast < float > ( LOBES_SAMPLES ), 1.0f );

}

void graphics::lobes_table ( stock::list < uint16_t >& out ) {

	for ( int32_t y = 0; y < LOBES_ROWS; y++ ) {

		for ( int32_t x = 0; x < REFLECTIONS_ACROSS; x++ ) {

			out.push ( stock::half_from_float ( lobes_cloth_strength ( static_cast < float > ( x ) / static_cast < float > ( REFLECTIONS_ACROSS - 1 ), static_cast < float > ( y ) / static_cast < float > ( LOBES_ROWS - 1 ) ) ) );

			for ( int32_t c = 0; c < 3; c++ )
				out.push ( 0 );

		}

	}

}