#include "graphics/mirrors/mirrors.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::mirrors_source =
	"float4 mirrors_seen ( float3 from, float3 toward, float rough, float pixel_deep ) {\n"
	"\tfloat4 knobs = mesh_lamps [ 40u ];\n"
	"\tfloat2 size = mesh_lamps [ 39u ].xy;\n"
	"\tif ( knobs.x <= 0.0 || rough >= knobs.w )\n"
	"\t\treturn float4 ( 0.0 );\n"
	"\tfloat4 start = mesh_camera.view_projection * float4 ( from, 1 );\n"
	"\tfloat4 stop = mesh_camera.view_projection * float4 ( from + toward * knobs.y, 1 );\n"
	"\tfloat run = 1.0;\n"
	"\tif ( stop.w < 0.02 )\n"
	"\t\trun = ( start.w - 0.02 ) / max ( start.w - stop.w, 0.0001 );\n"
	"\tif ( run <= 0.0 )\n"
	"\t\treturn float4 ( 0.0 );\n"
	"\tstop = lerp ( start, stop, run );\n"
	"\tfloat3 first = start.xyz / start.w;\n"
	"\tfloat3 last = stop.xyz / stop.w;\n"
	"\tfloat2 going = last.xy - first.xy;\n"
	"\tfloat2 edge = ( float2 ( going.x < 0.0 ? -1.0 : 1.0, going.y < 0.0 ? -1.0 : 1.0 ) - first.xy ) / float2 ( abs ( going.x ) < 0.000001 ? 0.000001 : going.x, abs ( going.y ) < 0.000001 ? 0.000001 : going.y );\n"
	"\tfloat inside = clamp ( min ( abs ( edge.x ), abs ( edge.y ) ), 0.0, 1.0 );\n"
	"\tfloat2 pixels = abs ( going ) * size * ( 0.5 * inside );\n"
	"\tfloat steps = clamp ( ceil ( max ( pixels.x, pixels.y ) ), 1.0, 64.0 );\n"
	"\tfloat before = 0.0;\n"
	"\tfloat was = mesh_deep_away ( first.z );\n"
	"\tfloat entered = was;\n"
	"\tfloat cover = 0.0;\n"
	"\tfor ( int i = 0; i < int ( steps ); i++ ) {\n"
	"\t\tfloat share = ( float ( i ) + 1.0 ) / steps * inside;\n"
	"\t\tfloat away = mesh_deep_away ( lerp ( first.z, last.z, share ) );\n"
	"\t\tfloat depth = load ( mesh_deep, mirrors_pixel ( lerp ( first.xy, last.xy, share ), size ), 0 ).r;\n"
	"\t\tfloat surface = mesh_deep_away ( depth );\n"
	"\t\tfloat behind = away - surface;\n"
	"\t\tbool unseen = cover > 0.0 && surface > cover + knobs.z && behind < knobs.z + abs ( away - entered );\n"
	"\t\tif ( depth > 0.0 && behind > pixel_deep && ( unseen || behind < knobs.z + abs ( away - was ) ) ) {\n"
	"\t\t\tfloat near = before;\n"
	"\t\t\tfloat far = share;\n"
	"\t\t\tfor ( int k = 0; k < 6; k++ ) {\n"
	"\t\t\t\tfloat middle = ( near + far ) * 0.5;\n"
	"\t\t\t\tfloat met = load ( mesh_deep, mirrors_pixel ( lerp ( first.xy, last.xy, middle ), size ), 0 ).r;\n"
	"\t\t\t\tif ( met > 0.0 && mesh_deep_away ( lerp ( first.z, last.z, middle ) ) > mesh_deep_away ( met ) && ( !unseen || mesh_deep_away ( met ) > cover + knobs.z ) )\n"
	"\t\t\t\t\tfar = middle;\n"
	"\t\t\t\telse\n"
	"\t\t\t\t\tnear = middle;\n"
	"\t\t\t}\n"
	"\t\t\tfloat reached = mesh_deep_away ( lerp ( first.z, last.z, far ) );\n"
	"\t\t\tfloat found = load ( mesh_deep, mirrors_pixel ( lerp ( first.xy, last.xy, far ), size ), 0 ).r;\n"
	"\t\t\tif ( unseen )\n"
	"\t\t\t\tfar = min ( far + 0.75 * inside / max ( max ( pixels.x, pixels.y ), 1.0 ), inside );\n"
	"\t\t\tif ( found > 0.0 && ( unseen || reached - mesh_deep_away ( found ) < knobs.z ) )\n"
	"\t\t\t\treturn mirrors_light ( from, toward * ( knobs.y * run ), far * start.w / lerp ( stop.w, start.w, far ), rough, reached );\n"
	"\t\t}\n"
	"\t\tif ( depth > 0.0 && behind > pixel_deep )\n"
	"\t\t\tcover = surface;\n"
	"\t\telse {\n"
	"\t\t\tcover = 0.0;\n"
	"\t\t\tentered = away;\n"
	"\t\t}\n"
	"\t\tbefore = share;\n"
	"\t\twas = away;\n"
	"\t}\n"
	"\treturn float4 ( 0.0 );\n"
	"}\n"
	"\n"
	"int2 mirrors_pixel ( float2 seen, float2 size ) {\n"
	"\treturn clamp ( int2 ( float2 ( seen.x * 0.5 + 0.5, 0.5 - seen.y * 0.5 ) * size ), int2 ( 0, 0 ), int2 ( size ) - 1 );\n"
	"}\n"
	"\n"
	"float4 mirrors_light ( float3 from, float3 along, float share, float rough, float away ) {\n"
	"\tfloat4 knobs = mesh_lamps [ 40u ];\n"
	"\tfloat4x4 then = float4x4 ( mesh_lamps [ 41u ], mesh_lamps [ 42u ], mesh_lamps [ 43u ], mesh_lamps [ 44u ] );\n"
	"\tfloat4 spot = then * float4 ( from + along * share, 1 );\n"
	"\tif ( spot.w <= 0.0 )\n"
	"\t\treturn float4 ( 0.0 );\n"
	"\tfloat2 seen = spot.xy / spot.w;\n"
	"\tfloat2 margin = clamp ( ( 1.0 - abs ( seen ) ) * 8.0, 0.0, 1.0 );\n"
	"\tfloat gap = length ( along ) * share;\n"
	"\tfloat4x4 lens = mesh_camera.view_projection;\n"
	"\tfloat tall = length ( float3 ( lens [ 0 ].y, lens [ 1 ].y, lens [ 2 ].y ) ) * mesh_lamps [ 39u ].y * 0.5;\n"
	"\tfloat wide = rough * rough * gap * tall / ( dot ( float3 ( lens [ 0 ].w, lens [ 1 ].w, lens [ 2 ].w ), float3 ( lens [ 0 ].w, lens [ 1 ].w, lens [ 2 ].w ) ) > 0.0 ? max ( away, 0.02 ) : 1.0 );\n"
	"\tfloat fade = margin.x * margin.y * ( 1.0 - smoothstep ( 0.7, 1.0, gap / knobs.y ) ) * ( 1.0 - smoothstep ( knobs.w * 0.6, knobs.w, rough ) );\n"
	"\treturn float4 ( sample_level ( mesh_before, mesh_sky_filter, seen * float2 ( 0.5, -0.5 ) + 0.5, max ( log2 ( max ( wide, 1.0 ) ), 0.0 ) ).rgb, fade * knobs.x );\n"
	"}\n"
	"\n";

void graphics::mirrors_back ( const mirror_picture& before, const double* origin, float* out ) {

	stock::matrix4 last;

	stock::bytes_copy ( &last, before.view_projection, 64 );

	stock::matrix4 back = last * stock::translation ( { static_cast < float > ( origin [ 0 ] - before.origin [ 0 ] ), static_cast < float > ( origin [ 1 ] - before.origin [ 1 ] ), static_cast < float > ( origin [ 2 ] - before.origin [ 2 ] ) } );

	stock::bytes_copy ( out, &back, 64 );

}

void graphics::mirrors_head ( const mirror_view& view, const double* origin, float* out ) {

	out [ 0 ] = view.settings.strength;
	out [ 1 ] = view.settings.reach;
	out [ 2 ] = view.settings.thick;
	out [ 3 ] = view.settings.rough;
	mirrors_back ( *view.before, origin, out + 4 );

}
bool graphics::mirrors_keep ( behind_drawer& drawer, gpu::commands list, gpu::texture light, int32_t width, int32_t height, const float* view_projection, const double* origin, uint64_t camera, mirror_picture& out ) {

	tools::mark_scope marked ( "mirrored light", tools::mark_group::PASS );

	out.known = ( out.light.mips > 0 || behind_make ( drawer, light, width, height, out.light ) ) && behind_fill ( list, drawer, out.light );
	out.camera = camera;
	stock::bytes_copy ( out.view_projection, view_projection, 64 );
	stock::bytes_copy ( out.origin, origin, 24 );

	return out.known;

}

void graphics::mirrors_drop ( behind_drawer& drawer, mirror_picture& which ) {

	behind_drop ( drawer, which.light );
	which = mirror_picture ( );

}