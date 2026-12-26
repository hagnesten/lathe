#include "graphics/hazes/hazes.h"
#include "graphics/canvas/canvas.h"
#include "graphics/creases/creases.h"
#include "graphics/meshes/meshes.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::hazes_source =
	"\n"
	"struct haze_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"}\n"
	"\n"
	"struct haze_air {\n"
	"\tfloat fog;\n"
	"\tfloat mist;\n"
	"\tfloat3 tint;\n"
	"}\n"
	"\n"
	"vertex haze_to_pixel haze_vertex ( uint corner : vertex_index ) {\n"
	"\thaze_to_pixel out;\n"
	"\tout.position = float4 ( float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) ) * 2.0 - 1.0, 0, 1 );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"int2 haze_source ( int2 at ) {\n"
	"\treturn min ( at * 2, int2 ( mesh_lamps [ 39u ].xy ) - 1 );\n"
	"}\n"
	"\n"
	"float haze_away ( int2 at ) {\n"
	"\tfloat depth = load ( mesh_deep, at, 0 ).r;\n"
	"\treturn depth > 0.0 ? mesh_deep_away ( depth ) : 1000000.0;\n"
	"}\n"
	"\n"
	"float3 haze_ray ( int2 at ) {\n"
	"\tfloat4x4 lens = mesh_camera.view_projection;\n"
	"\tfloat2 spot = ( float2 ( at ) + 0.5 ) / mesh_lamps [ 39u ].xy * float2 ( 2.0, -2.0 ) + float2 ( -1.0, 1.0 );\n"
	"\tfloat3 ahead = float3 ( lens [ 0 ].w, lens [ 1 ].w, lens [ 2 ].w );\n"
	"\tfloat3 aside = float3 ( lens [ 0 ].x, lens [ 1 ].x, lens [ 2 ].x ) - ahead * spot.x;\n"
	"\tfloat3 above = float3 ( lens [ 0 ].y, lens [ 1 ].y, lens [ 2 ].y ) - ahead * spot.y;\n"
	"\tfloat3 ray = normalize ( cross ( aside, above ) );\n"
	"\treturn dot ( ray, ahead ) < 0.0 ? -ray : ray;\n"
	"}\n"
	"\n"
	"float haze_leaning ( float along ) {\n"
	"\tfloat forward = mesh_lamps [ uint ( mesh_camera.ambient.w ) ].x;\n"
	"\tfloat left = 1.0 + forward * forward - 2.0 * forward * along;\n"
	"\treturn ( 1.0 - forward * forward ) * 0.25 / ( left * sqrt ( left ) );\n"
	"}\n"
	"\n"
	"float haze_dice ( int3 at ) {\n"
	"\tuint mixed = uint ( at.x ) * 1597334677u ^ uint ( at.y ) * 3812015801u ^ uint ( at.z ) * 2798796415u;\n"
	"\tmixed = ( mixed ^ ( mixed >> 15u ) ) * 2246822519u;\n"
	"\treturn float ( ( mixed ^ ( mixed >> 13u ) ) & 65535u ) / 65535.0;\n"
	"}\n"
	"\n"
	"float haze_noise ( float3 at ) {\n"
	"\tint3 cell = int3 ( floor ( at ) );\n"
	"\tfloat3 part = at - floor ( at );\n"
	"\tpart = part * part * ( 3.0 - 2.0 * part );\n"
	"\tfloat near = lerp ( lerp ( haze_dice ( cell ), haze_dice ( cell + int3 ( 1, 0, 0 ) ), part.x ), lerp ( haze_dice ( cell + int3 ( 0, 1, 0 ) ), haze_dice ( cell + int3 ( 1, 1, 0 ) ), part.x ), part.y );\n"
	"\tfloat far = lerp ( lerp ( haze_dice ( cell + int3 ( 0, 0, 1 ) ), haze_dice ( cell + int3 ( 1, 0, 1 ) ), part.x ), lerp ( haze_dice ( cell + int3 ( 0, 1, 1 ) ), haze_dice ( cell + int3 ( 1, 1, 1 ) ), part.x ), part.y );\n"
	"\treturn lerp ( near, far, part.z );\n"
	"}\n"
	"\n"
	"haze_air haze_at ( float3 world, float away ) {\n"
	"\thaze_air found;\n"
	"\tfloat4 knobs = mesh_lamps [ 45u ];\n"
	"\tfound.fog = away > knobs.w ? knobs.x * exp ( min ( knobs.y * ( knobs.z - world.y ), 40.0 ) ) : 0.0;\n"
	"\tfound.mist = 0.0;\n"
	"\tfound.tint = float3 ( 0.0 );\n"
	"\tuint k = uint ( mesh_camera.ambient.w ) + 1u;\n"
	"\tuint count = uint ( mesh_camera.sun_color.w );\n"
	"\tfor ( uint i = 0u; i < count; i++ ) {\n"
	"\t\tfloat4 paint = mesh_lamps [ k + 3u ];\n"
	"\t\tfloat4 half = mesh_lamps [ k + 4u ];\n"
	"\t\tfloat4 puffs = mesh_lamps [ k + 5u ];\n"
	"\t\tfloat3 inside = float3 ( dot ( mesh_lamps [ k ], float4 ( world, 1 ) ), dot ( mesh_lamps [ k + 1u ], float4 ( world, 1 ) ), dot ( mesh_lamps [ k + 2u ], float4 ( world, 1 ) ) );\n"
	"\t\tfloat3 edges = ( 1.0 - abs ( inside ) ) * half.xyz;\n"
	"\t\tfloat deep = puffs.w > 0.5 ? ( 1.0 - length ( inside ) ) * min ( half.x, min ( half.y, half.z ) ) : min ( edges.x, min ( edges.y, edges.z ) );\n"
	"\t\tk += 6u;\n"
	"\t\tif ( deep <= 0.0 )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat share = saturate ( deep / half.w );\n"
	"\t\tfloat thick = paint.w * share * share * ( 3.0 - 2.0 * share );\n"
	"\t\tif ( puffs.x > 0.0 ) {\n"
	"\t\t\tfloat3 at = ( inside * half.xyz + float3 ( puffs.z, 0.0, puffs.z * 0.6 ) ) * puffs.y;\n"
	"\t\t\tfloat rolled = haze_noise ( at ) * 0.571 + haze_noise ( at * 2.03 + 17.0 ) * 0.286 + haze_noise ( at * 4.01 + 43.0 ) * 0.143;\n"
	"\t\t\tthick *= lerp ( 1.0, 2.0 * smoothstep ( 0.35, 0.65, rolled ), puffs.x );\n"
	"\t\t}\n"
	"\t\tfound.mist += thick;\n"
	"\t\tfound.tint += paint.rgb * thick;\n"
	"\t}\n"
	"\treturn found;\n"
	"}\n"
	"\n"
	"float haze_sun_open ( float3 world, float2 nudge ) {\n"
	"\tuint rings = uint ( mesh_lamps [ 16u ].y );\n"
	"\tfor ( uint c = 0u; c < rings; c++ ) {\n"
	"\t\tfloat4 knobs = mesh_lamps [ 17u + c ];\n"
	"\t\tfloat4x4 caster = float4x4 ( mesh_lamps [ c * 4u ], mesh_lamps [ c * 4u + 1u ], mesh_lamps [ c * 4u + 2u ], mesh_lamps [ c * 4u + 3u ] );\n"
	"\t\tfloat3 by_sun = ( caster * float4 ( world, 1 ) ).xyz;\n"
	"\t\tfloat2 off = abs ( by_sun.xy - mesh_lamps [ c * 4u + 3u ].xy ) * knobs.z;\n"
	"\t\tif ( off.x < 1.0 && off.y < 1.0 && by_sun.z > 0.0 && by_sun.z < 1.0 ) {\n"
	"\t\t\tfloat2 tile = clamp ( float2 ( by_sun.x * 0.5 + 0.5, 0.5 - by_sun.y * 0.5 ) + nudge * knobs.w, knobs.w, 1.0 - knobs.w );\n"
	"\t\t\tfloat2 corner = float2 ( float ( c & 1u ), float ( c >> 1u ) ) * 0.5;\n"
	"\t\t\treturn sample_level ( mesh_shadow, mesh_shadow_filter, corner + tile * 0.5, 0 ).r - by_sun.z > knobs.y ? 0.0 : 1.0;\n"
	"\t\t}\n"
	"\t}\n"
	"\treturn 1.0;\n"
	"}\n"
	"\n"
	"float haze_lamp_open ( float3 away, float3 place, float4 edge, float range, float2 nudge ) {\n"
	"\tif ( edge.z < 0.5 || mesh_lamps [ 16u ].w < 0.5 )\n"
	"\t\treturn 1.0;\n"
	"\tfloat3 size = abs ( away );\n"
	"\tuint face = 0u;\n"
	"\tif ( edge.z > 1.5 )\n"
	"\t\tface = size.x >= size.y && size.x >= size.z ? ( away.x > 0 ? 0u : 1u ) : ( size.y >= size.z ? ( away.y > 0 ? 2u : 3u ) : ( away.z > 0 ? 4u : 5u ) );\n"
	"\tuint tile = uint ( edge.y ) + face * 5u;\n"
	"\tfloat4x4 caster = float4x4 ( mesh_lamps [ tile ], mesh_lamps [ tile + 1u ], mesh_lamps [ tile + 2u ], mesh_lamps [ tile + 3u ] );\n"
	"\tfloat4 spot = mesh_lamps [ tile + 4u ];\n"
	"\tfloat4 by_lamp = caster * float4 ( place + away, 1 );\n"
	"\tfloat2 at = clamp ( float2 ( by_lamp.x / by_lamp.w * 0.5 + 0.5, 0.5 - by_lamp.y / by_lamp.w * 0.5 ) + nudge * spot.w, spot.w, 1.0 - spot.w );\n"
	"\tfloat nearest = sample_level ( mesh_lamp_shadow, mesh_shadow_filter, spot.xy + at * spot.z, 0 ).r;\n"
	"\treturn length ( away ) / range - 0.004 > nearest ? 0.0 : 1.0;\n"
	"}\n"
	"\n"
	"float3 haze_lamps ( float3 world, float3 ray, float wide, float2 nudge ) {\n"
	"\tfloat3 sum = float3 ( 0.0 );\n"
	"\tuint2 cell = mesh_lamp_cell ( world );\n"
	"\tfor ( uint i = 0u; i < cell.y; i++ ) {\n"
	"\t\tuint k = 54u + mesh_lamp_listed ( cell.x + i ) * 6u;\n"
	"\t\tfloat4 place = mesh_lamps [ k ];\n"
	"\t\tfloat4 tint = mesh_lamps [ k + 1u ];\n"
	"\t\tfloat4 aim = mesh_lamps [ k + 2u ];\n"
	"\t\tfloat4 edge = mesh_lamps [ k + 3u ];\n"
	"\t\tfloat4 side = mesh_lamps [ k + 4u ];\n"
	"\t\tfloat3 to_lamp = place.xyz - world;\n"
	"\t\tfloat gap = length ( to_lamp );\n"
	"\t\tif ( gap >= place.w )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat3 l = to_lamp / max ( gap, 0.0001 );\n"
	"\t\tfloat reach = gap / place.w;\n"
	"\t\tfloat window = 1.0 - reach * reach * reach * reach;\n"
	"\t\tfloat fade = window * window;\n"
	"\t\tfloat ahead = dot ( -l, aim.xyz );\n"
	"\t\tif ( tint.w > 1.5 ) {\n"
	"\t\t\tfloat area = 4.0 * side.w * edge.x;\n"
	"\t\t\tfade *= max ( ahead, 0.0 ) * area / ( 3.14159265 * gap * gap + area );\n"
	"\t\t} else {\n"
	"\t\t\tfade = ( uint ( edge.w ) & 65536u ) != 0u ? fade / ( gap * gap + wide * wide ) : fade / ( 1.0 + 8.0 * reach * reach );\n"
	"\t\t\tif ( tint.w > 0.5 )\n"
	"\t\t\t\tfade *= smoothstep ( aim.w, edge.x, ahead );\n"
	"\t\t}\n"
	"\t\tif ( fade <= 0.0 )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat3 shining = tint.rgb * ( fade * haze_lamp_open ( -to_lamp, place.xyz, edge, place.w, nudge ) * haze_leaning ( dot ( l, ray ) ) );\n"
	"\t\tif ( tint.w < 1.5 && side.w != 0.0 )\n"
	"\t\t\tshining *= mesh_lampshade_lit ( side.w, -to_lamp, aim, side.xyz, wide );\n"
	"\t\tif ( tint.w > 1.5 && mesh_lamps [ k + 5u ].y < 0.0 )\n"
	"\t\t\tshining *= mesh_lampshade_measured ( mesh_lamps [ k + 5u ].y, -to_lamp, aim, side.xyz, wide );\n"
	"\t\tsum += shining;\n"
	"\t}\n"
	"\treturn sum;\n"
	"}\n"
	"\n"
	"float2 haze_mists_met ( float3 ray, float far ) {\n"
	"\tfloat2 met = float2 ( far, 0.0 );\n"
	"\tuint k = uint ( mesh_camera.ambient.w ) + 1u;\n"
	"\tuint count = uint ( mesh_camera.sun_color.w );\n"
	"\tfor ( uint i = 0u; i < count; i++ ) {\n"
	"\t\tfloat3 from = float3 ( dot ( mesh_lamps [ k ], float4 ( mesh_camera.eye.xyz, 1 ) ), dot ( mesh_lamps [ k + 1u ], float4 ( mesh_camera.eye.xyz, 1 ) ), dot ( mesh_lamps [ k + 2u ], float4 ( mesh_camera.eye.xyz, 1 ) ) );\n"
	"\t\tfloat3 along = float3 ( dot ( mesh_lamps [ k ].xyz, ray ), dot ( mesh_lamps [ k + 1u ].xyz, ray ), dot ( mesh_lamps [ k + 2u ].xyz, ray ) );\n"
	"\t\talong = float3 ( abs ( along.x ) < 0.000001 ? 0.000001 : along.x, abs ( along.y ) < 0.000001 ? 0.000001 : along.y, abs ( along.z ) < 0.000001 ? 0.000001 : along.z );\n"
	"\t\tfloat3 one = ( -1.0 - from ) / along;\n"
	"\t\tfloat3 other = ( 1.0 - from ) / along;\n"
	"\t\tfloat3 enter = min ( one, other );\n"
	"\t\tfloat3 leave = max ( one, other );\n"
	"\t\tfloat first = max ( max ( enter.x, enter.y ), max ( enter.z, 0.0 ) );\n"
	"\t\tfloat last = min ( min ( leave.x, leave.y ), min ( leave.z, far ) );\n"
	"\t\tif ( first < last )\n"
	"\t\t\tmet = float2 ( min ( met.x, first ), max ( met.y, last ) );\n"
	"\t\tk += 6u;\n"
	"\t}\n"
	"\treturn met;\n"
	"}\n"
	"\n"
	"pixel float4 haze_march ( haze_to_pixel from ) {\n"
	"\tfloat4 setup = mesh_lamps [ uint ( mesh_camera.ambient.w ) ];\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tint2 seen = haze_source ( at );\n"
	"\tfloat3 ray = haze_ray ( seen );\n"
	"\tfloat3 ahead = normalize ( float3 ( mesh_camera.view_projection [ 0 ].w, mesh_camera.view_projection [ 1 ].w, mesh_camera.view_projection [ 2 ].w ) );\n"
	"\tfloat far = min ( haze_away ( seen ) / max ( dot ( ray, ahead ), 0.0001 ), setup.y );\n"
	"\tuint dice = ( ( uint ( at.x ) % 3u * 3u + uint ( at.y ) % 3u ) * 4u ) % 9u;\n"
	"\tfloat start = ( float ( dice ) + 0.5 ) / 9.0;\n"
	"\tfloat2 nudge = float2 ( at % 3 - 1 ) * 0.67;\n"
	"\tfloat3 toward = normalize ( -mesh_camera.sun.xyz );\n"
	"\tfloat3 sun = mesh_camera.sun_color.rgb * haze_leaning ( dot ( toward, ray ) );\n"
	"\tbool sunny = dot ( sun, float3 ( 1.0 ) ) > 0.0;\n"
	"\tbool beams = mesh_camera.sun.w > 0.5;\n"
	"\tfloat3 around = ( mesh_sky_lit ( float3 ( 0, 1, 0 ) ) + mesh_sky_lit ( float3 ( 0, -1, 0 ) ) ) * 0.5;\n"
	"\tfloat2 met = haze_mists_met ( ray, far );\n"
	"\tbool hit = met.x < met.y;\n"
	"\tif ( !hit )\n"
	"\t\tmet = float2 ( far, far );\n"
	"\tfloat inside = hit ? ( beams ? floor ( setup.z * 0.5 ) : setup.z ) : 0.0;\n"
	"\tfloat2 roots = sqrt ( met / far );\n"
	"\tfloat before = beams && roots.x > 0.0 ? max ( floor ( ( setup.z - inside ) * roots.x / ( roots.x + 1.0 - roots.y ) + 0.5 ), 1.0 ) : 0.0;\n"
	"\tfloat after = beams && roots.y < 1.0 ? max ( setup.z - inside - before, 1.0 ) : 0.0;\n"
	"\tfloat3 sum = float3 ( 0.0 );\n"
	"\tfloat fogged = 1.0;\n"
	"\tfloat misted = 1.0;\n"
	"\tfor ( int part = 0; part < 3; part++ ) {\n"
	"\t\tfloat count = part == 0 ? before : part == 1 ? inside : after;\n"
	"\t\tfloat2 ends = part == 0 ? float2 ( 0.0, roots.x ) : part == 1 ? met : float2 ( roots.y, 1.0 );\n"
	"\t\tfloat last = part == 1 ? met.x : far * ends.x * ends.x;\n"
	"\t\tfor ( int i = 0; i < int ( count ); i++ ) {\n"
	"\t\t\tfloat next = lerp ( ends.x, ends.y, float ( i + 1 ) / count );\n"
	"\t\t\tnext = part == 1 ? next : far * next * next;\n"
	"\t\t\tfloat wide = next - last;\n"
	"\t\t\tfloat away = last + wide * start;\n"
	"\t\t\tfloat3 world = mesh_camera.eye.xyz + ray * away;\n"
	"\t\t\tlast = next;\n"
	"\t\t\thaze_air air = haze_at ( world, away );\n"
	"\t\t\tfloat thick = air.fog + air.mist;\n"
	"\t\t\tif ( thick <= 0.0000001 )\n"
	"\t\t\t\tcontinue;\n"
	"\t\t\tfloat3 lit = haze_lamps ( world, ray, wide * 0.5, nudge ) * setup.w;\n"
	"\t\t\tif ( sunny ) {\n"
	"\t\t\t\tfloat3 shining = sun * ( haze_sun_open ( world, nudge ) * mesh_cloud_open ( world ) );\n"
	"\t\t\t\tif ( mesh_camera.eye.w > 0.5 )\n"
	"\t\t\t\t\tshining *= mesh_lampshade_sun ( world, -toward, wide * 0.5 );\n"
	"\t\t\t\tlit += shining;\n"
	"\t\t\t}\n"
	"\t\t\tfloat3 given = lit * ( float3 ( beams ? air.fog : 0.0 ) + air.tint ) + around * air.tint;\n"
	"\t\t\tsum += given * ( fogged * misted * ( 1.0 - exp ( -thick * wide ) ) / thick );\n"
	"\t\t\tfogged *= exp ( -air.fog * wide );\n"
	"\t\t\tmisted *= exp ( -air.mist * wide );\n"
	"\t\t}\n"
	"\t\tif ( part == 0 && !beams && hit )\n"
	"\t\t\tfogged = 1.0 - fog_share ( ray.y, met.x, mesh_camera.eye.y, mesh_lamps [ 45u ], 1.0 );\n"
	"\t}\n"
	"\treturn float4 ( sum, misted );\n"
	"}\n"
	"\n"
	"pixel float4 haze_lay ( haze_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tfloat2 place = float2 ( at ) * 0.5;\n"
	"\tfloat2 part = place - floor ( place );\n"
	"\tint2 last = ( int2 ( mesh_lamps [ 39u ].xy ) + 1 ) / 2 - 1;\n"
	"\tfloat here = haze_away ( at );\n"
	"\tfloat4 sum = float4 ( 0.0 );\n"
	"\tfloat whole = 0.0;\n"
	"\tfor ( int y = -1; y <= 2; y++ ) {\n"
	"\t\tfor ( int x = -1; x <= 2; x++ ) {\n"
	"\t\t\tfloat share = mesh_filter_share ( x, part.x ) * mesh_filter_share ( y, part.y );\n"
	"\t\t\tint2 there = clamp ( int2 ( floor ( place ) ) + int2 ( x, y ), int2 ( 0, 0 ), last );\n"
	"\t\t\tfloat off = abs ( haze_away ( haze_source ( there ) ) - here ) / here;\n"
	"\t\t\tshare /= 0.02 + max ( off - 0.05, 0.0 );\n"
	"\t\t\tsum += load ( mesh_behind, there, 0 ) * share;\n"
	"\t\t\twhole += share;\n"
	"\t\t}\n"
	"\t}\n"
	"\treturn sum / whole;\n"
	"}\n";

bool graphics::hazes_begin ( haze_drawer& drawer, const mesh_drawer& meshes, gpu::format light ) {

	stock::writer source;
	shade::result vertex_code;
	shade::result march_code;
	shade::result lay_code;
	gpu::pipeline_desc desc;

	drawer = haze_drawer ( );
	drawer.on = meshes.on;
	meshes_source ( source );
	source.add ( hazes_source );

	if ( !shaders_compile ( source.get ( ), "haze_vertex", vertex_code, drawer.problem ) || !shaders_compile ( source.get ( ), "haze_march", march_code, drawer.problem ) || !shaders_compile ( source.get ( ), "haze_lay", lay_code, drawer.problem ) )
		return false;

	drawer.vertex = shaders_make ( drawer.on, vertex_code );
	drawer.march = shaders_make ( drawer.on, march_code );
	drawer.lay = shaders_make ( drawer.on, lay_code );
	desc.vertex = drawer.vertex;
	desc.pixel = drawer.march;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = meshes.layouts [ i ];

	desc.draw_data_size = MESH_DRAW_DATA;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = gpu::format::RGBA16_FLOAT;
	desc.color_count = 1;
	desc.name = "light in fog";
	drawer.march_pipeline = gpu::pipeline_make ( drawer.on, desc );
	desc.pixel = drawer.lay;
	desc.colors [ 0 ] = light;
	desc.blends [ 0 ].on = true;
	desc.blends [ 0 ].color_from = gpu::blend_factor::ONE;
	desc.blends [ 0 ].color_to = gpu::blend_factor::SOURCE_ALPHA;
	desc.blends [ 0 ].alpha_from = gpu::blend_factor::ZERO;
	desc.blends [ 0 ].alpha_to = gpu::blend_factor::ONE;
	desc.name = "fog over light";
	drawer.lay_pipeline = gpu::pipeline_make ( drawer.on, desc );

	if ( !drawer.march_pipeline.value || !drawer.lay_pipeline.value )
		drawer.problem = stock::text ( "the pipelines for light in fog could not be made" );

	return drawer.problem.empty ( );

}

void graphics::hazes_end ( haze_drawer& drawer ) {

	gpu::pipeline_destroy ( drawer.on, drawer.march_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.lay_pipeline );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.march );
	gpu::shader_destroy ( drawer.on, drawer.lay );
	drawer = haze_drawer ( );

}

bool graphics::hazes_make ( gpu::device on, int32_t width, int32_t height, haze_picture& out ) {

	gpu::texture_desc desc;

	desc.width = ( width + 1 ) / 2;
	desc.height = ( height + 1 ) / 2;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "light in fog";
	out.light = gpu::texture_make ( on, desc );
	out.width = desc.width;
	out.height = desc.height;

	return out.light.value != 0;

}

void graphics::hazes_drop ( gpu::device on, haze_picture& which ) {

	gpu::texture_destroy ( on, which.light );
	which = haze_picture ( );

}

bool graphics::hazes_wanted ( const scene_view& view ) {

	return view.light.output == MESH_OUTPUT_LIT && ( !view.haze.mists.empty ( ) || ( view.haze.on && view.light.fog.density > 0.0f ) );

}

int64_t graphics::hazes_bytes ( const haze_scene& scene ) {

	return ( HAZES_HEAD_ROWS + static_cast < int64_t > ( scene.mists.count ( ) ) * HAZES_MIST_ROWS ) * 16;

}

void graphics::hazes_write ( const haze_scene& scene, float* into ) {

	into [ 0 ] = scene.forward;
	into [ 1 ] = scene.reach;
	into [ 2 ] = static_cast < float > ( scene.steps );
	into [ 3 ] = scene.lamps;
	into += HAZES_HEAD_ROWS * 4;

	for ( const mist_item& one : scene.mists ) {

		stock::bytes_copy ( into, one.inward, sizeof ( one.inward ) );
		stock::bytes_copy ( into + 12, one.color, sizeof ( one.color ) );
		stock::bytes_copy ( into + 16, one.half, sizeof ( one.half ) );
		into [ 15 ] = one.density;
		into [ 19 ] = one.soft;
		into [ 20 ] = one.uneven;
		into [ 21 ] = 1.0f / one.puffs;
		into [ 22 ] = one.drifted;
		into [ 23 ] = one.ball ? 1.0f : 0.0f;
		into += HAZES_MIST_ROWS * 4;

	}

}

bool graphics::hazes_pass ( haze_drawer& drawer, gpu::commands list, gpu::pipeline by, gpu::bind_set lit, const float* constants, gpu::texture into, int32_t width, int32_t height, const char* name ) {

	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, into );
	pass.colors [ 0 ].load = by.value == drawer.lay_pipeline.value ? gpu::load_choice::LOAD : gpu::load_choice::DISCARD;
	pass.color_count = 1;
	pass.width = width;
	pass.height = height;
	pass.name = name;

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( width ), static_cast < float > ( height ) );
	gpu::scissor_set ( list, 0, 0, width, height );

	bool fine = gpu::pipeline_set ( list, by ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 1, lit ) && gpu::draw ( list, 3 );

	gpu::pass_end ( list );

	return fine;

}

bool graphics::hazes_draw ( haze_drawer& drawer, mesh_drawer& meshes, gpu::commands list, const scene_view& view, const float* view_projection, gpu::texture light, int32_t width, int32_t height, haze_picture& into ) {

	tools::mark_scope marked ( "light in fog", tools::mark_group::PASS );
	float constants [ MESH_DRAW_DATA / 4 ];
	int64_t offset = 0;

	meshes_constants ( view_projection, view.eye, view.light, constants );
	meshes.extra_bytes = hazes_bytes ( view.haze );

	bool fine = meshes_lamps_write ( meshes, view_projection, view.eye, view.light, offset, constants [ 31 ] );

	meshes.extra_bytes = 0;

	if ( !fine )
		return false;

	hazes_write ( view.haze, meshes.extra );

	for ( int32_t i = 0; i < 3; i++ )
		constants [ 20 + i ] *= view.haze.sun;

	constants [ 19 ] = view.haze.on ? 1.0f : 0.0f;
	constants [ 23 ] = static_cast < float > ( view.haze.mists.count ( ) );
	constants [ 27 ] = static_cast < float > ( meshes.extra_at / 16 );

	gpu::bind_set lit = meshes_lamp_set ( meshes, offset, gpu::texture ( ) );

	fine = lit.value && hazes_pass ( drawer, list, drawer.march_pipeline, lit, constants, into.light, into.width, into.height, "light in fog" );
	lit = fine ? meshes_lamp_set ( meshes, offset, into.light ) : gpu::bind_set ( );
	fine = lit.value && hazes_pass ( drawer, list, drawer.lay_pipeline, lit, constants, light, width, height, "fog over light" );

	return fine;

}