#include "graphics/meshes/meshes.h"
#include "models/coarsening/coarsening.h"
#include "models/cores/cores.h"
#include "graphics/baked/dotting/dotting.h"
#include "graphics/baked/showing/showing.h"
#include "graphics/shadows/shadows.h"
#include "graphics/skies/skies.h"
#include "graphics/reflections/reflections.h"
#include "graphics/panels/panels.h"
#include "graphics/softness/softness.h"
#include "graphics/layering/layering.h"
#include "graphics/lobes/lobes.h"
#include "graphics/slices/slices.h"
#include "graphics/splats/laying/laying.h"
#include "graphics/traced/crowding/crowding.h"
#include "graphics/traced/lamping/lamping.h"
#include "graphics/wind/wind.h"
#include "graphics/facings/facings.h"
#include "graphics/shaders/shaders.h"
#include "gpu/blocks/blocks.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "tools/profiler/marks/marks.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"
#include "films/files/reading/reading.h"
#include "models/lands/shaping/shaping.h"
#include "models/loading/loading.h"
#include "models/outfits/joining/joining.h"
#include "models/picking/picking.h"
#include "models/trees/covering/covering.h"
#include "content/holding/holding.h"
#include "content/kinds/kinds.h"
#include "content/packs/mounting/mounting.h"
#include "image/decoding/decoding.h"
#include "image/pressed/pressed.h"
#include "graphics/pictures/pictures.h"
#include "graphics/palettes/palettes.h"
#include "stock/strings/writer/writer.h"
#include "gpu/device/device.h"

constinit const char* const graphics::mesh_shader_source =
	"struct mesh_point {\n"
	"\tfloat3 position;\n"
	"\tfloat3 normal;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 tangent;\n"
	"}\n"
	"\n"
	"struct mesh_tint {\n"
	"\tfloat4 share;\n"
	"}\n"
	"\n"
	"struct mesh_instance {\n"
	"\tfloat4 across;\n"
	"\tfloat4 up;\n"
	"\tfloat4 forward;\n"
	"\tfloat4 place;\n"
	"\tfloat4 color;\n"
	"\tfloat4 surface;\n"
	"\tfloat4 glow;\n"
	"\tfloat4 own;\n"
	"\tfloat4 fill;\n"
	"\tfloat4 top;\n"
	"\tfloat4 lit;\n"
	"}\n"
	"\n"
	"[draw] uniform mesh_camera {\n"
	"\tfloat4x4 view_projection;\n"
	"\tfloat4 sun;\n"
	"\tfloat4 sun_color;\n"
	"\tfloat4 ambient;\n"
	"\tfloat4 eye;\n"
	"}\n"
	"\n"
	"[pass] buffer < float4 > mesh_lamps;\n"
	"const float MESH_SHADOW_NUDGE = 1.5;\n"
	"const float MESH_SHADOW_BIAS = 2;\n"
	"const float MESH_CARD_GONE = 0.35;\n"
	"[pass] texture2d mesh_shadow;\n"
	"\n"
	"float4x4 mesh_ring ( uint c ) {\n"
	"\tuint k = c < 4u ? c * 4u : 54u + ( c - 4u ) * 5u;\n"
	"\treturn float4x4 ( mesh_lamps [ k ], mesh_lamps [ k + 1u ], mesh_lamps [ k + 2u ], mesh_lamps [ k + 3u ] );\n"
	"}\n"
	"\n"
	"float4 mesh_ring_knobs ( uint c ) {\n"
	"\treturn mesh_lamps [ c < 4u ? 17u + c : 58u + ( c - 4u ) * 5u ];\n"
	"}\n"
	"\n"
	"float2 mesh_ring_share ( ) {\n"
	"\treturn mesh_lamps [ 94u ].xy;\n"
	"}\n"
	"\n"
	"float2 mesh_ring_corner ( uint c ) {\n"
	"\tuint across = uint ( mesh_lamps [ 94u ].z );\n"
	"\treturn float2 ( float ( c % across ), float ( c / across ) ) * mesh_ring_share ( );\n"
	"}\n"
	"\n"
	"[pass] sampler mesh_shadow_filter;\n"
	"[pass] texture2d mesh_lamp_shadow;\n"
	"[pass] texture2d mesh_sky;\n"
	"[pass] texture2d mesh_sky_rough;\n"
	"[pass] texture2d_array mesh_surrounds;\n"
	"[pass] texture2d mesh_response;\n"
	"[pass] sampler mesh_sky_filter;\n"
	"[pass] texture2d mesh_behind;\n"
	"[pass] texture2d_array mesh_lampshades;\n"
	"[pass] sampler mesh_lampshade_filter;\n"
	"[pass] texture2d mesh_deep;\n"
	"[pass] texture2d mesh_open;\n"
	"[pass] texture2d mesh_before;\n"
	"[pass] texture2d mesh_facing;\n"
	"[pass] texture2d mesh_spread;\n"
	"[pass] texture2d mesh_cloud_shade;\n"
	"[pass] texture2d mesh_traced;\n"
	"[pass] texture2d mesh_spilled;\n"
	"[pass] texture2d mesh_sunned;\n"
	"[pass] texture2d mesh_lamped;\n"
	"[pass] texture2d mesh_crowded;\n"
	"[pass] buffer < uint > mesh_baked_corners;\n"
	"[pass] texture2d_array mesh_baked;\n"
	"[pass] texture2d_array mesh_silvers;\n"
	"[pass] texture2d mesh_sky_even;\n"
	"\n"
	"struct mesh_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat3 normal;\n"
	"\tfloat3 world;\n"
	"\tfloat4 color;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 finish;\n"
	"\tfloat4 tangent;\n"
	"\tfloat4 glow;\n"
	"\tfloat4 own;\n"
	"\tfloat4 fill;\n"
	"\tfloat4 top;\n"
	"\tfloat2 lit;\n"
	"\tfloat4 tint;\n"
	"\tfloat4 baked;\n"
	"}\n"
	"\n"
	"float3 mesh_ray ( float3 world, out float reach ) {\n"
	"\tfloat4x4 lens = mesh_camera.view_projection;\n"
	"\tfloat3 widening = float3 ( lens [ 0 ].w, lens [ 1 ].w, lens [ 2 ].w );\n"
	"\treach = 1000000.0;\n"
	"\tif ( dot ( widening, widening ) < 0.000000000001 )\n"
	"\t\treturn normalize ( -float3 ( lens [ 0 ].z, lens [ 1 ].z, lens [ 2 ].z ) );\n"
	"\tfloat3 away = world - mesh_camera.eye.xyz;\n"
	"\treach = length ( away );\n"
	"\treturn away / max ( reach, 0.0001 );\n"
	"}\n"
	"\n"
	"float4 mesh_answer ( float across, float row ) {\n"
	"\treturn sample_level ( mesh_response, mesh_sky_filter, float2 ( ( across * 32.0 + 0.5 ) / 33.0, ( row + 0.5 ) / 100.0 ), 0 );\n"
	"}\n"
	"\n"
	"float3 mesh_shade ( float3 n, float3 v, float3 l, float3 base, float metal, float rough, float3 again ) {\n"
	"\tfloat3 h = dot ( l + v, l + v ) > 0.000001 ? normalize ( l + v ) : n;\n"
	"\tfloat nl = max ( dot ( n, l ), 0.0 );\n"
	"\tfloat nv = max ( dot ( n, v ), 0.0001 );\n"
	"\tfloat nh = max ( dot ( n, h ), 0.0 );\n"
	"\tfloat vh = max ( dot ( v, h ), 0.0 );\n"
	"\tfloat a = max ( rough * rough, 0.002 );\n"
	"\tfloat a2 = a * a;\n"
	"\tfloat d = nh * nh * ( a2 - 1.0 ) + 1.0;\n"
	"\tfloat spread = a2 / ( 3.14159265 * d * d );\n"
	"\tfloat open = 0.5 / max ( nl * sqrt ( nv * nv * ( 1.0 - a2 ) + a2 ) + nv * sqrt ( nl * nl * ( 1.0 - a2 ) + a2 ), 0.00001 );\n"
	"\tfloat3 f0 = lerp ( float3 ( 0.04 ), base, metal );\n"
	"\tfloat3 fresnel = f0 + ( float3 ( 1.0 ) - f0 ) * pow ( 1.0 - vh, 5.0 );\n"
	"\tfloat3 mirror = fresnel * again * ( spread * open );\n"
	"\tfloat3 diffuse = ( float3 ( 1.0 ) - fresnel ) * ( 1.0 - metal ) * base;\n"
	"\treturn ( diffuse + mirror * 3.14159265 ) * nl;\n"
	"}\n"
	"\n"
	"float mesh_finer ( ) {\n"
	"\treturn mesh_lamps [ 16u ].x;\n"
	"}\n"
	"\n"
	"float mesh_lamp_seen ( float round, float gap ) {\n"
	"\treturn round / sqrt ( max ( 1.0 - round * round / max ( gap * gap, 0.000001 ), 0.04 ) );\n"
	"}\n"
	"\n"
	"uint2 mesh_lamp_cell ( float3 world ) {\n"
	"\tfloat4 ahead = mesh_lamps [ 36u ];\n"
	"\tfloat4 grid = mesh_lamps [ 37u ];\n"
	"\tif ( grid.z < 0.5 )\n"
	"\t\treturn uint2 ( 0u, 0u );\n"
	"\tfloat4 seen = mesh_camera.view_projection * float4 ( world, 1 );\n"
	"\tuint x = uint ( clamp ( ( seen.x / seen.w * 0.5 + 0.5 ) * 24.0, 0.0, 23.0 ) );\n"
	"\tuint y = uint ( clamp ( ( seen.y / seen.w * 0.5 + 0.5 ) * 14.0, 0.0, 13.0 ) );\n"
	"\tfloat deep = dot ( world, ahead.xyz ) + ahead.w;\n"
	"\tdeep = grid.z > 1.5 ? deep - grid.w : log2 ( max ( deep, 0.5 ) * 2.0 );\n"
	"\tuint slice = uint ( clamp ( deep * grid.x, 0.0, 31.0 ) );\n"
	"\tuint cell = ( slice * 14u + y ) * 24u + x;\n"
	"\tfloat4 two = mesh_lamps [ uint ( grid.y ) + ( cell >> 1u ) ];\n"
	"\tif ( ( cell & 1u ) == 0u )\n"
	"\t\treturn uint2 ( uint ( two.x ), uint ( two.y ) );\n"
	"\treturn uint2 ( uint ( two.z ), uint ( two.w ) );\n"
	"}\n"
	"\n"
	"uint mesh_lamp_listed ( uint at ) {\n"
	"\tfloat4 four = mesh_lamps [ uint ( mesh_lamps [ 37u ].y ) + 5376u + ( at >> 2u ) ];\n"
	"\tuint lane = at & 3u;\n"
	"\treturn uint ( lane < 2u ? ( lane == 0u ? four.x : four.y ) : ( lane == 2u ? four.z : four.w ) );\n"
	"}\n"
	"\n"
	"float3 mesh_sky_turned ( float3 toward ) {\n"
	"\tfloat4 panorama = mesh_lamps [ 33u ];\n"
	"\treturn float3 ( toward.x * panorama.x - toward.z * panorama.y, toward.y, toward.x * panorama.y + toward.z * panorama.x );\n"
	"}\n"
	"\n"
	"float3 mesh_sky_between ( float2 share ) {\n"
	"\tfloat3 middle = mesh_lamps [ 22u ].rgb;\n"
	"\treturn middle + ( mesh_lamps [ 21u ].rgb - middle ) * share.x + ( mesh_lamps [ 23u ].rgb - middle ) * share.y;\n"
	"}\n"
	"\n"
	"float2 mesh_panorama_at ( float3 toward ) {\n"
	"\treturn float2 ( atan2 ( toward.x, -toward.z ) * 0.15915494 + 0.5, acos ( clamp ( toward.y, -1.0, 1.0 ) ) * 0.31830989 );\n"
	"}\n"
	"\n"
	"float3 mesh_sky_lit ( float3 n ) {\n"
	"\tfloat strength = mesh_lamps [ 21u ].w;\n"
	"\tif ( mesh_lamps [ 22u ].w > 1.5 )\n"
	"\t\treturn sample_level ( mesh_sky_even, mesh_sky_filter, mesh_panorama_at ( n ), 0 ).rgb * strength;\n"
	"\tif ( mesh_lamps [ 33u ].w > 0 ) {\n"
	"\t\tfloat3 at = mesh_sky_turned ( n );\n"
	"\t\tfloat3 heard = mesh_lamps [ 24u ].rgb * 0.282095;\n"
	"\t\theard += mesh_lamps [ 25u ].rgb * ( 0.488603 * at.y ) + mesh_lamps [ 26u ].rgb * ( 0.488603 * at.z ) + mesh_lamps [ 27u ].rgb * ( 0.488603 * at.x );\n"
	"\t\theard += mesh_lamps [ 28u ].rgb * ( 1.092548 * at.x * at.y ) + mesh_lamps [ 29u ].rgb * ( 1.092548 * at.y * at.z ) + mesh_lamps [ 30u ].rgb * ( 0.315392 * ( 3.0 * at.z * at.z - 1.0 ) );\n"
	"\t\theard += mesh_lamps [ 31u ].rgb * ( 1.092548 * at.x * at.z ) + mesh_lamps [ 32u ].rgb * ( 0.546274 * ( at.x * at.x - at.y * at.y ) );\n"
	"\t\treturn max ( heard, float3 ( 0.0 ) ) * strength;\n"
	"\t}\n"
	"\tif ( mesh_lamps [ 22u ].w > 0.5 )\n"
	"\t\treturn mesh_sky_between ( mesh_answer ( sign ( n.y ) * sqrt ( abs ( n.y ) ) * 0.5 + 0.5, 33.0 ).ba ) * strength;\n"
	"\treturn mesh_camera.ambient.rgb * ( 0.8 + 0.2 * n.y );\n"
	"}\n"
	"\n"
	"float3 mesh_sky_seen ( float3 toward, float rough ) {\n"
	"\tfloat4 panorama = mesh_lamps [ 33u ];\n"
	"\tif ( panorama.w > 0 ) {\n"
	"\t\tfloat2 at = mesh_panorama_at ( mesh_sky_turned ( toward ) );\n"
	"\t\tfloat3 sharp = sample_level ( mesh_sky, mesh_sky_filter, at, max ( log2 ( rough * rough * panorama.z ), 0.0 ) ).rgb;\n"
	"\t\tfloat3 spread = sample_level ( mesh_sky_rough, mesh_sky_filter, at, max ( 4.0 + 2.0 * log2 ( rough ), 0.0 ) ).rgb;\n"
	"\t\treturn lerp ( sharp, spread, smoothstep ( 0.15, 0.25, rough ) ) * panorama.w;\n"
	"\t}\n"
	"\tif ( mesh_lamps [ 22u ].w > 0.5 )\n"
	"\t\treturn mesh_sky_between ( mesh_answer ( sign ( toward.y ) * sqrt ( abs ( toward.y ) ) * 0.5 + 0.5, rough * 32.0 ).ba );\n"
	"\treturn mesh_camera.ambient.rgb * lerp ( 0.35, 1.4, smoothstep ( -0.3, 0.7, toward.y ) );\n"
	"}\n"
	"\n"
	"float mesh_surround_share ( uint k, float3 world, float3 facing, out float3 inside ) {\n"
	"\tfloat4 half = mesh_lamps [ k + 3u ];\n"
	"\tinside = float3 ( dot ( mesh_lamps [ k ], float4 ( world, 1 ) ), dot ( mesh_lamps [ k + 1u ], float4 ( world, 1 ) ), dot ( mesh_lamps [ k + 2u ], float4 ( world, 1 ) ) );\n"
	"\tfloat3 off = float3 ( dot ( mesh_lamps [ k ].xyz, facing ), dot ( mesh_lamps [ k + 1u ].xyz, facing ), dot ( mesh_lamps [ k + 2u ].xyz, facing ) ) * half.w;\n"
	"\tfloat3 edges = ( 1.0 - abs ( inside + off ) ) * half.xyz;\n"
	"\treturn saturate ( 1.0 + min ( edges.x, min ( edges.y, edges.z ) ) / half.w );\n"
	"}\n"
	"\n"
	"float3 mesh_around_lit ( float3 world, float3 n ) {\n"
	"\tfloat4 setup = mesh_lamps [ 48u ];\n"
	"\tfloat3 sum = float3 ( 0.0 );\n"
	"\tfloat left = 1.0;\n"
	"\tuint k = uint ( setup.z );\n"
	"\tfor ( uint i = 0u; i < uint ( setup.y ) && left > 0.0; i++ ) {\n"
	"\t\tfloat3 inside;\n"
	"\t\tfloat4 knobs = mesh_lamps [ k + 5u ];\n"
	"\t\tfloat share = left * mesh_surround_share ( k, world, n, inside ) * knobs.y;\n"
	"\t\tif ( share > 0.0 )\n"
	"\t\t\tsum += sample_level ( mesh_surrounds, mesh_sky_filter, float3 ( mesh_panorama_at ( n ), mesh_lamps [ k + 4u ].w + knobs.w * 2.0 ), 3 ).rgb * ( share * knobs.z );\n"
	"\t\tleft -= share;\n"
	"\t\tk += 6u;\n"
	"\t}\n"
	"\treturn left > 0.0 ? sum + mesh_sky_lit ( n ) * left : sum;\n"
	"}\n"
	"\n"
	"float3 mesh_dot_color ( uint from ) {\n"
	"\treturn float3 ( float ( from & 511u ), float ( ( from >> 9u ) & 511u ), float ( ( from >> 18u ) & 511u ) ) * exp2 ( float ( from >> 27u ) - 24.0 );\n"
	"}\n"
	"\n"
	"float mesh_dot_open ( uint walls, uint axis, float way ) {\n"
	"\tfloat wall = float ( ( walls >> ( ( axis * 2u + ( way < 0.0 ? 1u : 0u ) ) * 5u ) ) & 31u ) / 31.0;\n"
	"\treturn wall >= 1.0 ? 1.0 : saturate ( ( wall - abs ( way ) ) * 8.0 + 0.5 );\n"
	"}\n"
	"\n"
	"float4 mesh_dots_lit ( float3 world, float3 smooth, float3 n ) {\n"
	"\tfloat setup = mesh_lamps [ 53u ].w;\n"
	"\tfloat3 sum = float3 ( 0.0 );\n"
	"\tfloat left = 1.0;\n"
	"\tuint k = uint ( setup );\n"
	"\tuint grids = uint ( fract ( setup ) * 32.0 + 0.5 );\n"
	"\tfor ( uint i = 0u; i < grids && left > 0.0; i++ ) {\n"
	"\t\tfloat4 counts = mesh_lamps [ k + 3u ];\n"
	"\t\tfloat4 apart = mesh_lamps [ k + 4u ];\n"
	"\t\tfloat3 from = world + smooth * ( min ( apart.x, min ( apart.y, apart.z ) ) * 0.2 );\n"
	"\t\tfloat3 cell = float3 ( dot ( mesh_lamps [ k ], float4 ( from, 1 ) ), dot ( mesh_lamps [ k + 1u ], float4 ( from, 1 ) ), dot ( mesh_lamps [ k + 2u ], float4 ( from, 1 ) ) );\n"
	"\t\tfloat3 edges = min ( cell + 0.5, counts.xyz - 0.5 - cell );\n"
	"\t\tfloat share = left * saturate ( 1.0 + min ( edges.x, min ( edges.y, edges.z ) ) * 2.0 );\n"
	"\t\tif ( share > 0.0 ) {\n"
	"\t\t\tfloat3 at = clamp ( cell, float3 ( 0.0 ), counts.xyz - 1.0 );\n"
	"\t\t\tfloat3 low = min ( floor ( at ), max ( counts.xyz - 2.0, float3 ( 0.0 ) ) );\n"
	"\t\t\tfloat3 part = at - low;\n"
	"\t\t\tfloat3 facing = float3 ( dot ( mesh_lamps [ k ].xyz, n ), dot ( mesh_lamps [ k + 1u ].xyz, n ), dot ( mesh_lamps [ k + 2u ].xyz, n ) ) * apart.xyz;\n"
	"\t\t\tuint3 side = uint3 ( facing.x < 0.0 ? 1u : 0u, facing.y < 0.0 ? 3u : 2u, facing.z < 0.0 ? 5u : 4u );\n"
	"\t\t\tfloat3 given = float3 ( 0.0 );\n"
	"\t\t\tfloat total = 0.0;\n"
	"\t\t\tfor ( uint c = 0u; c < 8u; c++ ) {\n"
	"\t\t\t\tfloat3 step = float3 ( float ( c & 1u ), float ( ( c >> 1u ) & 1u ), float ( c >> 2u ) );\n"
	"\t\t\t\tfloat3 near = lerp ( 1.0 - part, part, step );\n"
	"\t\t\t\tfloat weight = near.x * near.y * near.z;\n"
	"\t\t\t\tif ( weight <= 0.0 )\n"
	"\t\t\t\t\tcontinue;\n"
	"\t\t\t\tfloat3 spot = low + step;\n"
	"\t\t\t\tuint first = uint ( counts.w ) + ( uint ( spot.x ) + uint ( counts.x ) * ( uint ( spot.y ) + uint ( counts.y ) * uint ( spot.z ) ) ) * 7u;\n"
	"\t\t\t\tuint walls = mesh_baked_corners [ first + 6u ];\n"
	"\t\t\t\tif ( ( walls & 1073741824u ) != 0u )\n"
	"\t\t\t\t\tcontinue;\n"
	"\t\t\t\tfloat3 way = part - step;\n"
	"\t\t\t\tweight *= max ( mesh_dot_open ( walls, 0u, way.x ) * mesh_dot_open ( walls, 1u, way.y ) * mesh_dot_open ( walls, 2u, way.z ), 0.0001 );\n"
	"\t\t\t\tgiven += ( mesh_dot_color ( mesh_baked_corners [ first + side.x ] ) * ( facing.x * facing.x ) + mesh_dot_color ( mesh_baked_corners [ first + side.y ] ) * ( facing.y * facing.y ) + mesh_dot_color ( mesh_baked_corners [ first + side.z ] ) * ( facing.z * facing.z ) ) * weight;\n"
	"\t\t\t\ttotal += weight;\n"
	"\t\t\t}\n"
	"\t\t\tif ( total > 0.0 ) {\n"
	"\t\t\t\tsum += given * ( share * apart.w / total );\n"
	"\t\t\t\tleft -= share;\n"
	"\t\t\t}\n"
	"\t\t}\n"
	"\t\tk += 5u;\n"
	"\t}\n"
	"\treturn float4 ( sum, 1.0 - left );\n"
	"}\n"
	"\n"
	"float3 mesh_around_seen ( float3 world, float3 facing, float3 toward, float rough ) {\n"
	"\tfloat4 setup = mesh_lamps [ 48u ];\n"
	"\tfloat3 sum = float3 ( 0.0 );\n"
	"\tfloat left = 1.0;\n"
	"\tuint k = uint ( setup.z );\n"
	"\tfor ( uint i = 0u; i < uint ( setup.y ) && left > 0.0; i++ ) {\n"
	"\t\tfloat3 inside;\n"
	"\t\tfloat4 middle = mesh_lamps [ k + 4u ];\n"
	"\t\tfloat4 knobs = mesh_lamps [ k + 5u ];\n"
	"\t\tfloat share = left * mesh_surround_share ( k, world, facing, inside ) * knobs.x;\n"
	"\t\tif ( share > 0.0 ) {\n"
	"\t\t\tfloat3 along = float3 ( dot ( mesh_lamps [ k ].xyz, toward ), dot ( mesh_lamps [ k + 1u ].xyz, toward ), dot ( mesh_lamps [ k + 2u ].xyz, toward ) );\n"
	"\t\t\tfloat3 far = max ( 1.0 - inside * sign ( along ), float3 ( 0.0 ) ) / max ( abs ( along ), float3 ( 0.000001 ) );\n"
	"\t\t\tfloat2 at = mesh_panorama_at ( normalize ( world + toward * min ( far.x, min ( far.y, far.z ) ) - middle.xyz ) );\n"
	"\t\t\tfloat3 sharp = sample_level ( mesh_surrounds, mesh_sky_filter, float3 ( at, middle.w ), max ( log2 ( rough * rough * 81.487331 ), 0.0 ) ).rgb;\n"
	"\t\t\tfloat3 spread = sample_level ( mesh_surrounds, mesh_sky_filter, float3 ( at, middle.w + knobs.w ), max ( 5.0 + 2.0 * log2 ( rough ), 1.0 ) ).rgb;\n"
	"\t\t\tsum += lerp ( sharp, spread, smoothstep ( 0.15, 0.25, rough ) ) * ( share * knobs.z );\n"
	"\t\t}\n"
	"\t\tleft -= share;\n"
	"\t\tk += 6u;\n"
	"\t}\n"
	"\treturn left > 0.0 ? sum + mesh_sky_seen ( toward, rough ) * left : sum;\n"
	"}\n"
	"\n"
	"mesh_to_pixel mesh_placed ( mesh_point point, mesh_instance from ) {\n"
	"\tmesh_to_pixel out;\n"
	"\tfloat3 world = from.across.xyz * point.position.x + from.up.xyz * point.position.y + from.forward.xyz * point.position.z + from.place.xyz;\n"
	"\tfloat3 side = cross ( from.up.xyz, from.forward.xyz );\n"
	"\tfloat3 turned = side * point.normal.x + cross ( from.forward.xyz, from.across.xyz ) * point.normal.y + cross ( from.across.xyz, from.up.xyz ) * point.normal.z;\n"
	"\tout.normal = dot ( side, from.across.xyz ) < 0 ? -turned : turned;\n"
	"\tout.world = wind_moved ( world, point.position, out.normal, from.up.xyz, float2 ( from.across.w, from.up.w ), float2 ( from.forward.w, from.place.w ) );\n"
	"\tout.position = mesh_camera.view_projection * float4 ( out.world, 1 );\n"
	"\tout.color = from.color;\n"
	"\tout.uv = point.uv;\n"
	"\tout.finish = from.surface;\n"
	"\tfloat4 along = from.across * point.tangent.x + from.up * point.tangent.y + from.forward * point.tangent.z;\n"
	"\tout.tangent = float4 ( along.xyz, dot ( side, from.across.xyz ) < 0 ? -point.tangent.w : point.tangent.w );\n"
	"\tout.glow = from.glow;\n"
	"\tout.own = from.own;\n"
	"\tout.fill = from.fill;\n"
	"\tout.top = from.top;\n"
	"\tout.lit = from.lit.xy;\n"
	"\tout.tint = float4 ( 1, 1, 1, 1 );\n"
	"\tout.baked = float4 ( 0.0 );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float4 mesh_baked_at ( float4 lit, uint point ) {\n"
	"\tif ( lit.z < 0.5 || lit.w <= 0.0 )\n"
	"\t\treturn float4 ( 0.0 );\n"
	"\tuint place = ( uint ( lit.z - 0.5 ) + point ) * 2u;\n"
	"\tuint corner = mesh_baked_corners [ place ];\n"
	"\treturn float4 ( float ( corner & 65535u ) / 65535.0, float ( corner >> 16u ) / 65535.0, lit.w, float ( mesh_baked_corners [ place + 1u ] ) );\n"
	"}\n"
	"\n"
	"vertex mesh_to_pixel mesh_vertex ( mesh_point point, mesh_instance from, mesh_tint tint, uint at : vertex_index ) {\n"
	"\tmesh_to_pixel out = mesh_placed ( point, from );\n"
	"\tout.tint = tint.share;\n"
	"\tout.baked = mesh_baked_at ( from.lit, at );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float mesh_filter_share ( int step, float part ) {\n"
	"\treturn step < 0 ? 1.0 - part : ( step > 1 ? part : 1.0 );\n"
	"}\n"
	"\n"
	"float3 mesh_lampshade ( float slot, float2 uv, float texels ) {\n"
	"\tfloat level = clamp ( log2 ( max ( texels, 1.0 ) ), 0.0, 9.0 );\n"
	"\tfloat edge = 0.0009765625 * exp2 ( ceil ( level ) );\n"
	"\treturn sample_level ( mesh_lampshades, mesh_lampshade_filter, float3 ( uv.x, clamp ( uv.y, edge, 1.0 - edge ), slot - 1.0 ), level ).rgb;\n"
	"}\n"
	"\n"
	"float3 mesh_lampshade_lit ( float slot, float3 away, float4 aim, float3 across, float pixel_wide ) {\n"
	"\tfloat3 seen = float3 ( dot ( away, across ), dot ( away, cross ( across, aim.xyz ) ), dot ( away, aim.xyz ) );\n"
	"\tif ( slot > 0.0 ) {\n"
	"\t\tfloat wide = max ( sqrt ( max ( 1.0 - aim.w * aim.w, 0.0 ) ) / max ( aim.w, 0.0001 ) * seen.z, 0.0001 );\n"
	"\t\tfloat2 uv = float2 ( seen.x, -seen.y ) / wide * 0.5 + float2 ( 0.5 );\n"
	"\t\treturn mesh_lampshade ( slot, uv, pixel_wide * 256.0 / wide );\n"
	"\t}\n"
	"\tfloat gap = max ( length ( seen ), 0.0001 );\n"
	"\tfloat ahead = abs ( seen.x ) + abs ( seen.z ) > 0.000001 ? seen.z : 1.0;\n"
	"\tfloat2 uv = float2 ( atan2 ( seen.x, ahead ) * 0.15915494 + 0.5, acos ( clamp ( seen.y / gap, -1.0, 1.0 ) ) * 0.31830989 );\n"
	"\treturn mesh_lampshade ( -slot, uv, pixel_wide * 162.97466 / gap );\n"
	"}\n"
	"\n"
	"float3 mesh_lampshade_panel ( float slot, float2 corner, float3 way, float away, float3 middle, float3 across, float3 up ) {\n"
	"\tfloat level = clamp ( log2 ( max ( away * 128.0, 1.0 ) ), 0.0, 8.0 );\n"
	"\tfloat edge = 0.001953125 * exp2 ( level );\n"
	"\tfloat2 uv = clamp ( panel_place ( way, middle, across, up ), float2 ( edge ), float2 ( 1.0 - edge ) );\n"
	"\treturn sample_level ( mesh_lampshades, mesh_lampshade_filter, float3 ( ( corner + uv ) * 0.5, slot - 1.0 ), level ).rgb;\n"
	"}\n"
	"\n"
	"panel_sums mesh_lampshade_quarters ( float slot, float3 n, float3 v, float4 lobe, float3 middle, float3 across, float3 up ) {\n"
	"\tfloat4 even = float4 ( 1.0, 0.0, 0.0, 1.0 );\n"
	"\tfloat3 wide = across * 0.5;\n"
	"\tfloat3 high = up * 0.5;\n"
	"\tfloat2 whole = float2 ( 0.0000001 );\n"
	"\tpanel_sums shown;\n"
	"\tshown.matte = float3 ( 0.0 );\n"
	"\tshown.shine = float3 ( 0.0 );\n"
	"\tfor ( uint i = 0u; i < 4u; i++ ) {\n"
	"\t\tfloat2 corner = float2 ( float ( i & 1u ), float ( i >> 1u ) );\n"
	"\t\tfloat3 at = middle + wide * ( 1.0 - 2.0 * corner.x ) + high * ( 1.0 - 2.0 * corner.y );\n"
	"\t\tpanel_sums sums = panel_both ( n, v, lobe, at, wide, high, false );\n"
	"\t\tfloat2 share = abs ( float2 ( sums.matte.z, sums.shine.z ) );\n"
	"\t\tshown.matte += share.x * mesh_lampshade_panel ( slot, corner, panel_way ( n, v, even, sums.matte ), panel_away ( n, v, even, at, wide, high ), at, wide, high );\n"
	"\t\tshown.shine += share.y * mesh_lampshade_panel ( slot, corner, panel_way ( n, v, lobe, sums.shine ), panel_away ( n, v, lobe, at, wide, high ), at, wide, high );\n"
	"\t\twhole += share;\n"
	"\t}\n"
	"\tshown.matte /= whole.x;\n"
	"\tshown.shine /= whole.y;\n"
	"\treturn shown;\n"
	"}\n"
	"\n"
	"float3 mesh_lampshade_measured ( float slot, float3 away, float4 aim, float3 across, float pixel_wide ) {\n"
	"\tfloat ahead = dot ( away, aim.xyz ) / max ( length ( away ), 0.0001 );\n"
	"\treturn mesh_lampshade_lit ( slot, away, aim, across, pixel_wide ) * ( aim.w / max ( ahead, 0.02 ) );\n"
	"}\n"
	"\n"
	"float3 mesh_lampshade_leaving ( float slot, float3 way, float3 at, float4 aim, float3 side, float pixel_wide ) {\n"
	"\treturn mesh_lampshade_measured ( slot, normalize ( dot ( way, at ) < 0.0 ? way : -way ), aim, side, pixel_wide );\n"
	"}\n"
	"\n"
	"panel_sums mesh_lampshade_profile ( float slot, float3 n, float3 v, float4 lobe, float3 middle, float3 across, float3 up, float4 aim, float3 side, float pixel_wide ) {\n"
	"\tfloat4 even = float4 ( 1.0, 0.0, 0.0, 1.0 );\n"
	"\tfloat3 wide = across * 0.5;\n"
	"\tfloat3 high = up * 0.5;\n"
	"\tfloat2 whole = float2 ( 0.0000001 );\n"
	"\tpanel_sums shown;\n"
	"\tshown.matte = float3 ( 0.0 );\n"
	"\tshown.shine = float3 ( 0.0 );\n"
	"\tfor ( uint i = 0u; i < 4u; i++ ) {\n"
	"\t\tfloat3 at = middle + wide * ( 1.0 - 2.0 * float ( i & 1u ) ) + high * ( 1.0 - 2.0 * float ( i >> 1u ) );\n"
	"\t\tpanel_sums sums = panel_both ( n, v, lobe, at, wide, high, false );\n"
	"\t\tfloat2 share = abs ( float2 ( sums.matte.z, sums.shine.z ) );\n"
	"\t\tshown.matte += share.x * mesh_lampshade_leaving ( slot, panel_way ( n, v, even, sums.matte ), at, aim, side, pixel_wide );\n"
	"\t\tshown.shine += share.y * mesh_lampshade_leaving ( slot, panel_way ( n, v, lobe, sums.shine ), at, aim, side, pixel_wide );\n"
	"\t\twhole += share;\n"
	"\t}\n"
	"\tshown.matte /= whole.x;\n"
	"\tshown.shine /= whole.y;\n"
	"\treturn shown;\n"
	"}\n"
	"\n"
	"float3 mesh_lampshade_sun ( float3 world, float3 aim, float pixel_wide ) {\n"
	"\tfloat3 across = float3 ( mesh_lamps [ 30u ].w, mesh_lamps [ 31u ].w, mesh_lamps [ 32u ].w );\n"
	"\tfloat tall = mesh_lamps [ 23u ].w;\n"
	"\tfloat2 uv = mesh_lamps [ 34u ].zw + float2 ( dot ( world, across ), -dot ( world, cross ( across, aim ) ) * tall );\n"
	"\tfloat level = clamp ( log2 ( max ( pixel_wide * length ( across ) * max ( tall, 1.0 ) * 512.0, 1.0 ) ), 0.0, 9.0 );\n"
	"\treturn sample_level ( mesh_lampshades, mesh_lampshade_filter, float3 ( uv, mesh_camera.eye.w - 1.0 ), level ).rgb;\n"
	"}\n"
	"\n"
	"float mesh_cloud_open ( float3 world ) {\n"
	"\tfloat4 layer = mesh_lamps [ 49u ];\n"
	"\tif ( layer.w <= 0.0 )\n"
	"\t\treturn 1.0;\n"
	"\tfloat4 map = mesh_lamps [ 50u ];\n"
	"\tfloat2 at = ( world.xz + map.zw * ( layer.x - world.y ) - map.xy ) * layer.z;\n"
	"\tfloat inside = saturate ( ( 0.5 - max ( abs ( at.x ), abs ( at.y ) ) ) * 10.0 );\n"
	"\tfloat under = saturate ( ( layer.x + layer.y - world.y ) / layer.y );\n"
	"\tif ( inside * under <= 0.0 )\n"
	"\t\treturn 1.0;\n"
	"\tfloat open = max ( sample_level ( mesh_cloud_shade, mesh_sky_filter, at + 0.5, 0 ).r, 0.000001 );\n"
	"\treturn lerp ( 1.0, pow ( open, under ), layer.w * inside );\n"
	"}\n"
	"\n"
	"float mesh_deep_away ( float depth ) {\n"
	"\tfloat4 by = mesh_lamps [ 38u ];\n"
	"\treturn ( by.x * depth + by.y ) / ( by.z * depth + by.w );\n"
	"}\n"
	"\n"
	"int2 mesh_nearest ( float4 position ) {\n"
	"\tint2 last = int2 ( mesh_lamps [ 39u ].xy ) - 1;\n"
	"\tfloat here = mesh_deep_away ( position.z );\n"
	"\tfloat least = 1000000.0;\n"
	"\tint2 nearest = int2 ( -1, -1 );\n"
	"\tfor ( int i = 0; i < 5; i++ ) {\n"
	"\t\tint2 by = int2 ( i == 1 ? 1 : i == 2 ? -1 : 0, i == 3 ? 1 : i == 4 ? -1 : 0 );\n"
	"\t\tint2 there = clamp ( int2 ( position.xy ) + by, int2 ( 0, 0 ), last );\n"
	"\t\tfloat depth = load ( mesh_deep, there, 0 ).r;\n"
	"\t\tfloat off = depth > 0.0 ? abs ( mesh_deep_away ( depth ) - here ) : least;\n"
	"\t\tif ( off < least ) {\n"
	"\t\t\tleast = off;\n"
	"\t\t\tnearest = there;\n"
	"\t\t}\n"
	"\t}\n"
	"\treturn nearest;\n"
	"}\n"
	"\n"
	"float4 mesh_opened ( float4 position ) {\n"
	"\tint2 at = mesh_nearest ( position );\n"
	"\treturn at.x < 0 ? float4 ( 1.0, 0.0, 0.0, 0.0 ) : load ( mesh_open, at, 0 );\n"
	"}\n"
	"\n"
	"float4 mesh_gathered_one ( bool matte, int2 at ) {\n"
	"\treturn matte ? load ( mesh_spilled, at, 0 ) : load ( mesh_traced, at, 0 );\n"
	"}\n"
	"\n"
	"float4 mesh_gathered ( bool matte, float4 position ) {\n"
	"\tint2 at = mesh_nearest ( position );\n"
	"\tif ( at.x < 0 )\n"
	"\t\treturn float4 ( 0.0 );\n"
	"\tint2 room = matte ? int2 ( size ( mesh_spilled ) ) : int2 ( size ( mesh_traced ) );\n"
	"\tif ( float ( room.x ) >= mesh_lamps [ 39u ].x )\n"
	"\t\treturn mesh_gathered_one ( matte, at );\n"
	"\tfloat here = mesh_deep_away ( load ( mesh_deep, at, 0 ).r );\n"
	"\tfloat3 light = float3 ( 0.0 );\n"
	"\tfloat total = 0.0;\n"
	"\tfor ( int i = 0; i < 4; i++ ) {\n"
	"\t\tint2 there = min ( ( at >> int2 ( 1 ) ) + int2 ( i & 1, i >> 1 ), room - 1 );\n"
	"\t\tfloat4 one = mesh_gathered_one ( matte, there );\n"
	"\t\tfloat off = abs ( mesh_deep_away ( load ( mesh_deep, there * 2, 0 ).r ) - here );\n"
	"\t\tfloat2 aside = abs ( float2 ( there * 2 - at ) ) * 0.5;\n"
	"\t\tfloat share = one.a * max ( 1.0 - aside.x, 0.0 ) * max ( 1.0 - aside.y, 0.0 ) / ( 0.001 + off / max ( here, 0.01 ) );\n"
	"\t\tlight += one.rgb * share;\n"
	"\t\ttotal += share;\n"
	"\t}\n"
	"\treturn total > 0.0 ? float4 ( light / total, 1.0 ) : float4 ( 0.0 );\n"
	"}\n"
	"\n"
	"float2 mesh_sun_open ( float4 position ) {\n"
	"\tif ( mesh_lamps [ 52u ].y < 0.5 )\n"
	"\t\treturn float2 ( 0.0 );\n"
	"\tint2 at = mesh_nearest ( position );\n"
	"\treturn at.x < 0 ? float2 ( 0.0 ) : load ( mesh_sunned, at, 0 ).ra;\n"
	"}\n"
	"\n"
	"float4 mesh_lamps_open ( float4 position ) {\n"
	"\tint2 at = mesh_nearest ( position );\n"
	"\treturn at.x < 0 ? float4 ( 0.0 ) : load ( mesh_lamped, at, 0 );\n"
	"}\n"
	"\n"
	"float4 mesh_crowd_open ( float4 position ) {\n"
	"\tint2 at = mesh_nearest ( position );\n"
	"\treturn at.x < 0 ? float4 ( 0.0 ) : load ( mesh_crowded, at, 0 );\n"
	"}\n"
	"\n"
	"float4 mesh_mirrored ( float4 position, float rough ) {\n"
	"\tfloat most = mesh_lamps [ 51u ].y;\n"
	"\tif ( rough >= most )\n"
	"\t\treturn float4 ( 0.0 );\n"
	"\tfloat4 light = mesh_gathered ( false, position );\n"
	"\treturn float4 ( light.rgb, light.a * mesh_lamps [ 51u ].z * ( 1.0 - smoothstep ( most * 0.75, most, rough ) ) );\n"
	"}\n"
	"\n"
	"float4 mesh_silver_seen ( float3 world, float3 facing, float3 toward, float rough ) {\n"
	"\tfloat4 setup = mesh_lamps [ 53u ];\n"
	"\tfloat fade = 1.0 - smoothstep ( 0.45, 0.6, rough );\n"
	"\tif ( setup.y < 0.5 || fade <= 0.0 )\n"
	"\t\treturn float4 ( 0.0 );\n"
	"\tfor ( uint i = 0u; i < uint ( setup.y ); i++ ) {\n"
	"\t\tuint k = uint ( setup.z ) + i * 5u;\n"
	"\t\tfloat3 at = float3 ( dot ( mesh_lamps [ k ], float4 ( world, 1 ) ), dot ( mesh_lamps [ k + 1u ], float4 ( world, 1 ) ), dot ( mesh_lamps [ k + 2u ], float4 ( world, 1 ) ) );\n"
	"\t\tfloat3 normal = mesh_lamps [ k + 2u ].xyz;\n"
	"\t\tfloat4 size = mesh_lamps [ k + 3u ];\n"
	"\t\tfloat4 knobs = mesh_lamps [ k + 4u ];\n"
	"\t\tif ( abs ( at.z ) > knobs.y || max ( abs ( at.x ), abs ( at.y ) ) > 1.0 || dot ( normal, facing ) < 0.5 )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat3 onward = toward - normal * ( 2.0 * dot ( normal, toward ) );\n"
	"\t\tfloat4 spot = mesh_camera.view_projection * float4 ( world + onward * knobs.x, 1 );\n"
	"\t\tif ( spot.w <= 0.0 )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat lens = length ( float3 ( mesh_camera.view_projection [ 0 ].y, mesh_camera.view_projection [ 1 ].y, mesh_camera.view_projection [ 2 ].y ) );\n"
	"\t\tfloat wide = rough * rough * knobs.w * lens * knobs.x / ( knobs.x + length ( world - mesh_camera.eye.xyz ) );\n"
	"\t\tfloat level = min ( log2 ( max ( wide * 0.5, 1.0 ) ), knobs.z );\n"
	"\t\tfloat edge = min ( exp2 ( level ) * 0.5 / knobs.w, 0.5 );\n"
	"\t\tfloat2 place = clamp ( float2 ( 0.5 ) - spot.xy / spot.w * 0.5, float2 ( edge ), float2 ( 1.0 - edge ) );\n"
	"\t\treturn float4 ( sample_level ( mesh_silvers, mesh_sky_filter, float3 ( place, size.z ), level ).rgb, size.w * fade );\n"
	"\t}\n"
	"\treturn float4 ( 0.0 );\n"
	"}\n"
	"\n"
	"float3 mesh_around_far ( float3 world, float3 toward ) {\n"
	"\tfloat strength = mesh_lamps [ 33u ].w > 0 || mesh_lamps [ 22u ].w > 0.5 ? mesh_lamps [ 21u ].w : 1.0;\n"
	"\treturn mesh_around_seen ( world, float3 ( 0.0 ), toward, 0.25 ) * strength;\n"
	"}\n"
	"\n"
	"float mesh_contact ( float3 from, float3 toward, float reach, float pixel_deep ) {\n"
	"\tif ( reach <= 0.0 )\n"
	"\t\treturn 1.0;\n"
	"\tfloat2 size = mesh_lamps [ 39u ].xy;\n"
	"\tfor ( int i = 0; i < 16; i++ ) {\n"
	"\t\tfloat share = ( float ( i ) + 0.5 ) * 0.0625;\n"
	"\t\tfloat4 spot = mesh_camera.view_projection * float4 ( from + toward * ( reach * share ), 1 );\n"
	"\t\tfloat3 seen = spot.xyz / max ( spot.w, 0.0001 );\n"
	"\t\tif ( spot.w <= 0.0 || abs ( seen.x ) >= 1.0 || abs ( seen.y ) >= 1.0 )\n"
	"\t\t\tbreak;\n"
	"\t\tfloat depth = load ( mesh_deep, int2 ( float2 ( seen.x * 0.5 + 0.5, 0.5 - seen.y * 0.5 ) * size ), 0 ).r;\n"
	"\t\tfloat behind = mesh_deep_away ( seen.z ) - mesh_deep_away ( depth );\n"
	"\t\tif ( depth > 0.0 && behind > pixel_deep && behind < reach * 0.5 )\n"
	"\t\t\treturn smoothstep ( 0.6, 1.0, share );\n"
	"\t}\n"
	"\treturn 1.0;\n"
	"}\n"
	"\n"
	"float mesh_rough_far ( float rough, float3 bump, float scale, float2 uv ) {\n"
	"\tfloat2 texels = look_bumps_size ( );\n"
	"\tfloat2 across = ddx ( uv ) * texels;\n"
	"\tfloat2 down = ddy ( uv ) * texels;\n"
	"\tfloat level = 0.5 * log2 ( max ( max ( dot ( across, across ), dot ( down, down ) ), 1.0 ) );\n"
	"\tfloat lost = max ( 0.996 - length ( bump ), 0.0 ) * min ( level, 1.0 );\n"
	"\tfloat sharp = rough * rough;\n"
	"\tfloat spread = 2.0 * lost * scale * scale;\n"
	"\tfloat held = pow ( sharp * sharp / max ( spread, 0.000001 ), 0.75 );\n"
	"\treturn min ( pow ( sharp * sharp + spread * ( 1.0 + held / ( held + 1.08 ) ), 0.25 ), 1.0 );\n"
	"}\n"
	"\n"
	"float4 surface_picture ( float2 uv ) {\n"
	"\treturn look_plain ( uv );\n"
	"}\n"
	"\n"
	"bool mesh_card_gone ( mesh_to_pixel from, float3 toward_eye ) {\n"
	"\tfloat3 face = cross ( ddx ( from.world ), ddy ( from.world ) );\n"
	"\tfloat seen = abs ( dot ( face, toward_eye ) ) / max ( length ( face ), 0.000000000000000001 );\n"
	"\tfloat whole = -mesh_material.through.w;\n"
	"\tfloat grain = fract ( 52.9829189 * fract ( dot ( from.position.xy, float2 ( 0.06711056, 0.00583715 ) ) ) );\n"
	"\treturn seen < whole * lerp ( MESH_CARD_GONE, 1.0, grain );\n"
	"}\n"
	"\n"
	"uint mesh_samples ( ) {\n"
	"\treturn uint ( mesh_lamps [ 53u ].x );\n"
	"}\n"
	"\n"
	"uint mesh_covered ( float open, float cut, uint samples ) {\n"
	"\tfloat2 steep = float2 ( ddx ( open ), ddy ( open ) );\n"
	"\tif ( cut <= 0.0 )\n"
	"\t\treturn 0xffffffffu;\n"
	"\tif ( samples < 2u )\n"
	"\t\treturn open < cut ? 0u : 0xffffffffu;\n"
	"\tuint across = samples == 2u ? 0x4cu : samples == 4u ? 0xa2e6u : 0xfb135d79u;\n"
	"\tuint down = samples == 2u ? 0x4cu : samples == 4u ? 0xea62u : 0x1f7d39b5u;\n"
	"\tuint covered = 0u;\n"
	"\tfor ( uint i = 0u; i < samples; i++ ) {\n"
	"\t\tfloat2 place = float2 ( float ( ( across >> ( i * 4u ) ) & 15u ), float ( ( down >> ( i * 4u ) ) & 15u ) ) * 0.0625 - 0.5;\n"
	"\t\tif ( open + dot ( steep, place ) >= cut )\n"
	"\t\t\tcovered |= 1u << i;\n"
	"\t}\n"
	"\treturn covered;\n"
	"}\n"
	"\n"
	"float4 mesh_surface_over ( mesh_to_pixel given, uint samples, out uint covered ) {\n"
	"\tmesh_to_pixel from = liquid_cut ( given );\n"
	"\tsurface_place at;\n"
	"\tsurface made;\n"
	"\tfloat3 n = normalize ( from.normal );\n"
	"\tat.world = from.world + float3 ( mesh_lamps [ 24u ].w, mesh_lamps [ 25u ].w, mesh_lamps [ 26u ].w );\n"
	"\tat.normal = n;\n"
	"\tfloat reach;\n"
	"\tat.toward_eye = -met_ray ( from, reach );\n"
	"\tfloat4 sunk = lobes_iris ( from.uv * mesh_material.tiling.xy + mesh_material.tiling.zw, mesh_material.strand.zw, n, from.tangent, at.toward_eye );\n"
	"\tfloat2 uv = sunk.xy;\n"
	"\tfloat4 worn = look_finish ( uv, mesh_finer ( ) );\n"
	"\tfloat bump_scale = from.finish.z * mesh_material.surface.z;\n"
	"\tat.uv = uv;\n"
	"\tat.time = mesh_lamps [ 27u ].w;\n"
	"\tat.own = from.own;\n"
	"\tat.below = liquid_below ( from );\n"
	"\tat.quality = mesh_lamps [ 51u ].x;\n"
	"\tat.tint = from.tint;\n"
	"\tmade.color = from.color * from.tint * mesh_material.color * look_color ( uv, mesh_finer ( ) );\n"
	"\tfloat3 bump = look_bumps ( uv, mesh_finer ( ) ).xyz * 2.0 - 1.0;\n"
	"\tmade.bump = bump * float3 ( bump_scale, bump_scale, 1.0 ) + float3 ( sunk.zw, 0.0 );\n"
	"\tmade.metal = from.finish.x * mesh_material.surface.x * worn.b;\n"
	"\tmade.rough = mesh_rough_far ( from.finish.y * mesh_material.surface.y * worn.g, bump, bump_scale, uv );\n"
	"\tmade.glow = ( from.glow.rgb + mesh_material.glow.rgb ) * look_glow ( uv, mesh_finer ( ) ).rgb;\n"
	"\tmade.shade = lerp ( 1.0, look_shade ( uv, mesh_finer ( ) ).r, from.glow.w + mesh_material.glow.w );\n"
	"\tmade.coat = mesh_material.coat.x;\n"
	"\tmade.coat_rough = mesh_material.coat.y;\n"
	"\tmade.stretch = mesh_material.coat.z;\n"
	"\tmade.stretch_turn = mesh_material.coat.w;\n"
	"\tmade.cloth = mesh_material.cloth.rgb;\n"
	"\tmade.cloth_rough = mesh_material.cloth.w;\n"
	"\tmade.through = mesh_material.through.rgb;\n"
	"\tmade.soft_spread = max ( mesh_material.through.w, 0.0 );\n"
	"\tmade.soft = mesh_material.soft.rgb;\n"
	"\tmade.soft_depth = mesh_material.soft.w;\n"
	"\tmade.glass = mesh_material.glass.x;\n"
	"\tmade.bend = mesh_material.glass.y;\n"
	"\tmade.thick = mesh_material.glass.z;\n"
	"\tmade.hair = mesh_material.strand.x;\n"
	"\tmade.hair_lift = mesh_material.strand.y;\n"
	"\tmade = layers_add ( made, from.uv, from.color * from.tint );\n"
	"\tmade = liquid_top ( made, from );\n"
	"\tmade.strand = float3 ( 0.0 );\n"
	"\tmade = paint ( made, at );\n"
	"\tfloat4 base = made.color;\n"
	"\tfloat3 glow = made.glow;\n"
	"\tfloat cut = max ( from.finish.w, mesh_material.surface.w );\n"
	"\tcovered = mesh_covered ( base.a, cut, samples );\n"
	"\tfloat level = floor ( from.lit.y * 0.25 + 0.5 );\n"
	"\tfloat share = from.lit.y - level * 4.0;\n"
	"\tif ( abs ( share ) > 0.0005 && detail_faded ( uint2 ( from.position.xy ), share ) )\n"
	"\t\tdiscard;\n"
	"\tif ( covered == 0u )\n"
	"\t\tdiscard;\n"
	"\tif ( cut > 0 && mesh_material.through.w < 0 && mesh_card_gone ( from, at.toward_eye ) )\n"
	"\t\tdiscard;\n"
	"\tif ( ( cut > 0 || min ( from.finish.w, mesh_material.surface.w ) < 0 ) && mesh_material.glass.w == 0 )\n"
	"\t\tbase.a = from.color.a * mesh_material.color.a;\n"
	"\tif ( mesh_lamps [ 34u ].x < -1.5 && mesh_lamps [ 34u ].x > -2.5 )\n"
	"\t\treturn float4 ( floor ( from.lit.x / 262144.0 ), 0.0, 0.0, 1.0 );\n"
	"\tfloat3 turned_across = ddx ( n );\n"
	"\tfloat3 turned_down = ddy ( n );\n"
	"\tfloat turning = dot ( turned_across, turned_across ) + dot ( turned_down, turned_down );\n"
	"\tfloat pixel_wide = sqrt ( length ( ddx ( from.world ) ) * length ( ddy ( from.world ) ) );\n"
	"\tfloat pixel_deep = abs ( dot ( ddx ( from.world ), mesh_lamps [ 36u ].xyz ) ) + abs ( dot ( ddy ( from.world ), mesh_lamps [ 36u ].xyz ) ) + pixel_wide * 0.1;\n"
	"\tmade = lobes_widen ( made, turning );\n"
	"\tfloat3 toward = normalize ( -mesh_camera.sun.xyz );\n"
	"\tfloat3 seen = at.toward_eye;\n"
	"\tfloat hand = from.tangent.w < 0 ? -1.0 : 1.0;\n"
	"\tif ( dot ( n, seen ) < 0 ) {\n"
	"\t\tn = -n;\n"
	"\t\thand = -hand;\n"
	"\t}\n"
	"\tfloat3 smooth = n;\n"
	"\tfloat3 t = from.tangent.xyz - n * dot ( n, from.tangent.xyz );\n"
	"\tif ( dot ( t, t ) < 0.000001 ) {\n"
	"\t\tt = cross ( n, abs ( n.y ) < 0.9 ? float3 ( 0.0, 1.0, 0.0 ) : float3 ( 1.0, 0.0, 0.0 ) );\n"
	"\t} else {\n"
	"\t\tt = normalize ( t );\n"
	"\t\tfloat3 b = cross ( n, t ) * hand;\n"
	"\t\tn = normalize ( t * made.bump.x + b * made.bump.y + n * made.bump.z );\n"
	"\t}\n"
	"\tmade = lobes_comb ( made, smooth, t, hand );\n"
	"\tfloat4 output = mesh_lamps [ 34u ];\n"
	"\tif ( output.x < -2.5 ) {\n"
	"\t\tfloat worn = clamp ( made.rough, 0.04, 1.0 );\n"
	"\t\tif ( turning > 0.0 )\n"
	"\t\t\tworn = min ( pow ( worn * worn * worn * worn + min ( turning * 0.5, 0.18 ), 0.25 ), 1.0 );\n"
	"\t\tfloat2 fold = n.xy / ( abs ( n.x ) + abs ( n.y ) + abs ( n.z ) );\n"
	"\t\treturn float4 ( n.z < 0.0 ? facing_turned ( fold ) : fold, worn, 1.0 + clamp ( made.metal, 0.0, 1.0 ) );\n"
	"\t}\n"
	"\tbool spreading = output.x < -0.5;\n"
	"\tif ( spreading ) {\n"
	"\t\tif ( made.soft_spread <= 0.0 )\n"
	"\t\t\treturn float4 ( 0.0 );\n"
	"\t\tbase.rgb = float3 ( 1.0 );\n"
	"\t\tmade.metal = 0.0;\n"
	"\t\tmade.glass = 0.0;\n"
	"\t\tmade.coat = 0.0;\n"
	"\t\tmade.cloth = float3 ( 0.0 );\n"
	"\t\tmade.hair = 0.0;\n"
	"\t}\n"
	"\tif ( output.x > 5.5 )\n"
	"\t\treturn float4 ( reveal ( output.x, made, n, seen, from.world, level, from.baked ), base.a );\n"
	"\tif ( output.x > 4.5 ) {\n"
	"\t\tbase.rgb = float3 ( 0.5 );\n"
	"\t\tmade.metal = 0.0;\n"
	"\t\tglow = float3 ( 0.0 );\n"
	"\t} else if ( output.x > 0.5 ) {\n"
	"\t\tif ( output.x < 1.5 )\n"
	"\t\t\treturn float4 ( base.rgb + glow, base.a );\n"
	"\t\tif ( output.x < 2.5 )\n"
	"\t\t\treturn float4 ( n * 0.5 + 0.5, base.a );\n"
	"\t\tif ( output.x > 3.5 ) {\n"
	"\t\t\tfloat3 flat = cross ( ddx ( from.world ), ddy ( from.world ) );\n"
	"\t\t\tfloat wide = length ( flat );\n"
	"\t\t\treturn float4 ( facing_pack ( wide > 0.0 ? flat * ( ( dot ( flat, seen ) < 0.0 ? -1.0 : 1.0 ) / wide ) : smooth, smooth ), 1.0 );\n"
	"\t\t}\n"
	"\t\tfloat4 axis = mesh_lamps [ 35u ];\n"
	"\t\tfloat depth = ( dot ( from.world, axis.xyz ) - axis.w ) * output.y;\n"
	"\t\treturn float4 ( depth, depth, depth, base.a );\n"
	"\t}\n"
	"\tfloat facing = dot ( n, toward );\n"
	"\tfloat slant = facing < 0 ? min ( dot ( smooth, toward ), -0.1 ) : max ( dot ( smooth, toward ), 0.1 );\n"
	"\tfloat unshaded = 1.0;\n"
	"\tfloat4 setup = mesh_lamps [ 16u ];\n"
	"\tfloat wide_sun = mesh_lamps [ 48u ].x;\n"
	"\tfloat2 traced_sun = mesh_sun_open ( from.position );\n"
	"\tif ( traced_sun.y > 0.0 && mesh_lamps [ 52u ].y < 1.5 )\n"
	"\t\tunshaded = traced_sun.x;\n"
	"\telse if ( setup.y > 0.5 && lobes_lit ( made, facing ) > 0 ) {\n"
	"\t\tuint rings = uint ( setup.y );\n"
	"\t\tfloat left = 1.0;\n"
	"\t\tunshaded = 0.0;\n"
	"\t\tfor ( uint c = 0u; c < rings; c++ ) {\n"
	"\t\t\tfloat4 knobs = mesh_ring_knobs ( c );\n"
	"\t\t\tfloat4x4 caster = mesh_ring ( c );\n"
	"\t\t\tfloat4 by_sun = caster * float4 ( from.world + smooth * ( ( facing < 0 ? -knobs.x : knobs.x ) * MESH_SHADOW_NUDGE ), 1 );\n"
	"\t\t\tfloat2 off = abs ( by_sun.xy - caster [ 3 ].xy ) * knobs.z;\n"
	"\t\t\tif ( off.x < 1.0 && off.y < 1.0 && by_sun.z > 0 && by_sun.z < 1 ) {\n"
	"\t\t\t\tfloat2 tile_uv = float2 ( by_sun.x * 0.5 + 0.5, 0.5 - by_sun.y * 0.5 );\n"
	"\t\t\t\tfloat2 corner = mesh_ring_corner ( c );\n"
	"\t\t\t\tfloat2 place = tile_uv / knobs.w - float2 ( 0.5 );\n"
	"\t\t\t\tfloat2 part = place - floor ( place );\n"
	"\t\t\t\tfloat2 lean = ( caster * float4 ( smooth, 0 ) ).xy * float2 ( -0.5, 0.5 ) * ( knobs.x / knobs.w * knobs.y / slant );\n"
	"\t\t\t\tfloat open = wide_sun > 0.0 ? 9.0 * soft_sun ( made, corner, place, lean, by_sun.z, knobs, wide_sun, facing ) : 0.0;\n"
	"\t\t\t\tfor ( int dy = -1; dy <= 2 && wide_sun == 0.0; dy++ ) {\n"
	"\t\t\t\t\tfor ( int dx = -1; dx <= 2; dx++ ) {\n"
	"\t\t\t\t\t\tfloat2 away = float2 ( float ( dx ), float ( dy ) ) - part;\n"
	"\t\t\t\t\t\tfloat nearest = sample_level ( mesh_shadow, mesh_shadow_filter, corner + ( place + away + float2 ( 0.5 ) ) * knobs.w * mesh_ring_share ( ), 0 ).r;\n"
	"\t\t\t\t\t\tfloat behind = ( ( nearest - by_sun.z - dot ( away, lean ) ) / knobs.y - MESH_SHADOW_BIAS ) * knobs.x;\n"
	"\t\t\t\t\t\topen += lobes_open ( made, behind, knobs.x, facing ) * mesh_filter_share ( dx, part.x ) * mesh_filter_share ( dy, part.y );\n"
	"\t\t\t\t\t}\n"
	"\t\t\t\t}\n"
	"\t\t\t\tfloat share = left * clamp ( ( 1.0 - max ( off.x, off.y ) ) * setup.z, 0.0, 1.0 );\n"
	"\t\t\t\tunshaded += share * open / 9.0;\n"
	"\t\t\t\tleft -= share;\n"
	"\t\t\t\tif ( left <= 0.0 )\n"
	"\t\t\t\t\tbreak;\n"
	"\t\t\t}\n"
	"\t\t}\n"
	"\t\tunshaded += left;\n"
	"\t}\n"
	"\tif ( traced_sun.y > 0.0 )\n"
	"\t\tunshaded = min ( unshaded, traced_sun.x );\n"
	"\tuint lit = uint ( from.lit.x + 0.5 );\n"
	"\tfloat4 nearby = mesh_lamps [ 39u ];\n"
	"\tfloat3 lifted = from.world + smooth * ( pixel_wide * 0.5 );\n"
	"\tif ( traced_sun.y <= 0.0 && facing > 0.0 && unshaded > 0.0 )\n"
	"\t\tunshaded *= mesh_contact ( lifted, toward, nearby.z, pixel_deep ) * met_sun ( from.world, smooth, toward );\n"
	"\tfloat metal = clamp ( made.metal, 0.0, 1.0 );\n"
	"\tfloat rough = clamp ( made.rough, 0.04, 1.0 );\n"
	"\tif ( turning > 0.0 )\n"
	"\t\trough = min ( pow ( rough * rough * rough * rough + min ( turning * 0.5, 0.18 ), 0.25 ), 1.0 );\n"
	"\tfloat3 tint = base.rgb;\n"
	"\tfloat passes = lobes_passes ( made );\n"
	"\tbase.rgb *= 1.0 - passes;\n"
	"\tfloat3 f0 = lerp ( float3 ( 0.04 ), base.rgb, metal );\n"
	"\tfloat2 strength = mesh_answer ( max ( dot ( n, seen ), 0.0 ), rough * 32.0 ).rg;\n"
	"\tfloat3 again = float3 ( 1.0 ) + f0 * ( 1.0 / max ( strength.x + strength.y, 0.0001 ) - 1.0 );\n"
	"\tfloat3 sheen = ( f0 * strength.x + float3 ( strength.y ) ) * again;\n"
	"\tfloat3 shiny = sheen;\n"
	"\tif ( spreading ) {\n"
	"\t\tagain = float3 ( 0.0 );\n"
	"\t\tshiny = float3 ( 0.0 );\n"
	"\t}\n"
	"\tfloat4 around = nearby.w > 0.5 ? mesh_opened ( from.position ) : float4 ( 1.0, 0.0, 0.0, 0.0 );\n"
	"\tfloat3 lent;\n"
	"\tfloat open = around.r * met_open ( from, smooth, lent );\n"
	"\tfloat3 thrown = ( nearby.w > 1.5 ? around.gba : lent ) * made.shade;\n"
	"\tlent *= made.shade;\n"
	"\tmade.shade *= open;\n"
	"\tfloat3 bounce = lobes_bounce ( made, n, t, seen, rough );\n"
	"\tfloat4 traced = mesh_mirrored ( from.position, rough );\n"
	"\tfloat3 sky_lit = mesh_around_lit ( from.world, n );\n"
	"\tfloat3 sky_seen = mesh_around_seen ( from.world, smooth, bounce, rough );\n"
	"\tfloat4 spilled = mesh_lamps [ 52u ].x <= 0.0 ? float4 ( 0.0 ) : mesh_gathered ( true, from.position );\n"
	"\tif ( from.baked.z > 0.0 ) {\n"
	"\t\tfloat3 kept = sample_level ( mesh_baked, mesh_sky_filter, float3 ( from.baked.xy, floor ( from.baked.w + 0.5 ) ), 0 ).rgb * from.baked.z;\n"
	"\t\tfloat3 even = mesh_around_lit ( from.world, smooth );\n"
	"\t\tfloat leaning = dot ( even, float3 ( 1.0 ) ) > 0.0001 ? clamp ( dot ( sky_lit, float3 ( 1.0 ) ) / dot ( even, float3 ( 1.0 ) ), 0.5, 2.0 ) : 1.0;\n"
	"\t\tfloat share = dot ( kept, float3 ( 1.0 ) ) / max ( dot ( even, float3 ( 1.0 ) ), 0.0001 );\n"
	"\t\tsky_lit = kept * leaning / max ( open, 0.05 );\n"
	"\t\tsky_seen *= lerp ( 1.0, min ( share, 1.0 ), smoothstep ( 0.2, 0.6, rough ) );\n"
	"\t\tthrown = float3 ( 0.0 );\n"
	"\t} else if ( spilled.a > 0.0 ) {\n"
	"\t\tfloat3 given = spilled.rgb * mesh_lamps [ 52u ].x / max ( open, 0.05 );\n"
	"\t\tfloat share = dot ( given, float3 ( 1.0 ) ) * open / max ( dot ( sky_lit, float3 ( 1.0 ) ), 0.0001 );\n"
	"\t\tsky_lit = given;\n"
	"\t\tsky_seen *= lerp ( 1.0, min ( share, 1.0 ), smoothstep ( 0.2, 0.6, rough ) );\n"
	"\t\tthrown = float3 ( 0.0 );\n"
	"\t} else if ( mesh_lamps [ 53u ].w > 0.0 ) {\n"
	"\t\tfloat4 given = mesh_dots_lit ( from.world, smooth, n );\n"
	"\t\tfloat3 now = sky_lit * ( 1.0 - given.a ) + given.rgb;\n"
	"\t\tfloat share = dot ( now, float3 ( 1.0 ) ) / max ( dot ( sky_lit, float3 ( 1.0 ) ), 0.0001 );\n"
	"\t\tsky_lit = now;\n"
	"\t\tsky_seen *= lerp ( 1.0, min ( share, 1.0 ), smoothstep ( 0.2, 0.6, rough ) );\n"
	"\t\tthrown *= 1.0 - given.a;\n"
	"\t}\n"
	"\tfloat4 met = traced.a < 1.0 ? mirrors_seen ( lifted, bounce, rough, pixel_deep ) : float4 ( 0.0 );\n"
	"\tfloat4 silver = mesh_silver_seen ( from.world, smooth, bounce, rough );\n"
	"\tfloat3 mirrored = lerp ( lerp ( sky_seen, met.rgb / max ( open, 0.05 ), met.a ), traced.rgb / max ( open, 0.05 ), traced.a );\n"
	"\tif ( silver.a > 0.0 )\n"
	"\t\tmirrored = lerp ( mirrored, silver.rgb / max ( open, 0.05 ), silver.a );\n"
	"\tfloat3 sky = sky_lit * base.rgb * ( 1.0 - metal ) * ( float3 ( 1.0 ) - sheen ) + shiny * mirrored;\n"
	"\tif ( passes > 0.0 )\n"
	"\t\tsky += met_behind ( from, made, n, seen, clamp ( made.rough, 0.04, 1.0 ) ) * tint * ( float3 ( 1.0 ) - sheen ) * passes;\n"
	"\tfloat3 color = lobes_sky ( made, from.world, sky, n, smooth, seen, base.rgb ) * made.shade + base.rgb * ( 1.0 - metal ) * ( float3 ( 1.0 ) - sheen ) * thrown + shiny * lent;\n"
	"\tfloat3 sun = ( lit & uint ( mesh_lamps [ 29u ].w ) ) == 0u ? float3 ( 0.0 ) : mesh_camera.sun_color.rgb * mesh_cloud_open ( from.world );\n"
	"\tif ( mesh_camera.eye.w > 0.5 )\n"
	"\t\tsun *= mesh_lampshade_sun ( from.world, -toward, pixel_wide );\n"
	"\tcolor += lobes_shade ( made, at, n, smooth, t, seen, toward, base.rgb, metal, rough, again, sun, unshaded );\n"
	"\tfloat4 lobe = mesh_answer ( sqrt ( 1.0 - clamp ( dot ( n, seen ), 0.0, 1.0 ) ), 34.0 + rough * 32.0 );\n"
	"\tuint2 cell = met_cell ( from.world );\n"
	"\tfloat4 lamped = float4 ( -1.0 );\n"
	"\tfloat4 crowd = float4 ( -1.0 );\n"
	"\tfloat3 crowded = float3 ( 0.0 );\n"
	"\tfor ( uint i = 0u; i < cell.y; i++ ) {\n"
	"\t\tuint k = 95u + met_lamp ( cell.x + i ) * 6u;\n"
	"\t\tfloat4 place = mesh_lamps [ k ];\n"
	"\t\tfloat4 tint = mesh_lamps [ k + 1u ];\n"
	"\t\tfloat4 aim = mesh_lamps [ k + 2u ];\n"
	"\t\tfloat4 edge = mesh_lamps [ k + 3u ];\n"
	"\t\tfloat3 to_lamp = place.xyz - from.world;\n"
	"\t\tfloat gap = length ( to_lamp );\n"
	"\t\tuint about = uint ( edge.w );\n"
	"\t\tif ( gap >= place.w || ( lit & about & 65535u ) == 0u || ( from.baked.z > 0.0 && ( about & 131072u ) != 0u ) )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat3 l = to_lamp / max ( gap, 0.0001 );\n"
	"\t\tfloat reach = gap / place.w;\n"
	"\t\tfloat window = clamp ( 1.0 - reach * reach * reach * reach, 0.0, 1.0 );\n"
	"\t\tfloat fade = window * window;\n"
	"\t\tif ( tint.w < 1.5 )\n"
	"\t\t\tfade = ( about & 65536u ) != 0u ? fade / max ( gap * gap, 0.0001 ) : fade / ( 1.0 + 8.0 * reach * reach );\n"
	"\t\tfloat4 made_of = mesh_lamps [ k + 5u ];\n"
	"\t\tif ( tint.w > 1.5 && made_of.z < 1.5 && dot ( to_lamp, aim.xyz ) >= 0.0 )\n"
	"\t\t\tcontinue;\n"
	"\t\tif ( tint.w > 0.5 && tint.w < 1.5 )\n"
	"\t\t\tfade = fade * smoothstep ( aim.w, edge.x, dot ( -l, aim.xyz ) );\n"
	"\t\tfloat4 side = mesh_lamps [ k + 4u ];\n"
	"\t\tfloat3 wide = side.xyz * side.w;\n"
	"\t\tfloat3 high = cross ( side.xyz, aim.xyz ) * edge.x;\n"
	"\t\tif ( tint.w < 1.5 || made_of.z > 2.5 ) {\n"
	"\t\t\twide = normalize ( cross ( l, abs ( l.y ) < 0.9 ? float3 ( 0.0, 1.0, 0.0 ) : float3 ( 1.0, 0.0, 0.0 ) ) ) * mesh_lamp_seen ( made_of.w, gap );\n"
	"\t\t\thigh = cross ( l, wide );\n"
	"\t\t} else if ( made_of.z > 1.5 ) {\n"
	"\t\t\tfloat3 level = cross ( side.xyz, l );\n"
	"\t\t\tfloat sine = max ( length ( level ), 0.0001 );\n"
	"\t\t\thigh = level * ( mesh_lamp_seen ( edge.x, gap * sine ) / sine );\n"
	"\t\t}\n"
	"\t\tfloat reached = 1.0;\n"
	"\t\tuint slot_traced = uint ( fract ( edge.z ) * 16.0 );\n"
	"\t\tfloat open_traced = -1.0;\n"
	"\t\tbool among = false;\n"
	"\t\tfloat3 before = color;\n"
	"\t\tif ( slot_traced > 7u && fade > 0 && dot ( smooth, l ) > 0.0 ) {\n"
	"\t\t\tif ( crowd.a < 0.0 )\n"
	"\t\t\t\tcrowd = mesh_crowd_open ( from.position );\n"
	"\t\t\tamong = crowd.a > 0.0;\n"
	"\t\t\topen_traced = among ? 1.0 : -1.0;\n"
	"\t\t} else if ( slot_traced > 0u && slot_traced < 8u && fade > 0 && dot ( smooth, l ) > 0.0 ) {\n"
	"\t\t\tif ( lamped.a < 0.0 )\n"
	"\t\t\t\tlamped = mesh_lamps_open ( from.position );\n"
	"\t\t\tuint channel = slot_traced & 3u;\n"
	"\t\t\tif ( lamped.a > 0.0 )\n"
	"\t\t\t\topen_traced = channel == 1u ? lamped.x : channel == 2u ? lamped.y : lamped.z;\n"
	"\t\t}\n"
	"\t\tif ( open_traced >= 0.0 && ( slot_traced & 4u ) == 0u ) {\n"
	"\t\t\treached = open_traced;\n"
	"\t\t} else if ( edge.z > 0.5 && setup.w > 0.5 && fade > 0 && made_of.w > 0.0 ) {\n"
	"\t\t\tfloat3 probe = from.world + smooth * ( ( gap * 0.008 + 0.01 ) * ( dot ( smooth, l ) < 0 ? -1.0 : 1.0 ) );\n"
	"\t\t\treached = soft_lamp ( made, place.xyz, probe - place.xyz, smooth, wide, high, tint.w > 1.5 && ( made_of.z < 0.5 || ( made_of.z > 1.5 && made_of.z < 2.5 ) ), place.w, edge, dot ( n, l ) );\n"
	"\t\t} else if ( edge.z > 0.5 && setup.w > 0.5 && fade > 0 ) {\n"
	"\t\t\tfloat3 probe = from.world + n * ( ( gap * 0.008 + 0.01 ) * ( dot ( n, l ) < 0 ? -1.0 : 1.0 ) );\n"
	"\t\t\tfloat3 away = probe - place.xyz;\n"
	"\t\t\tfloat3 size = abs ( away );\n"
	"\t\t\tuint face = 0u;\n"
	"\t\t\tif ( edge.z > 1.5 )\n"
	"\t\t\t\tface = size.x >= size.y && size.x >= size.z ? ( away.x > 0 ? 0u : 1u ) : ( size.y >= size.z ? ( away.y > 0 ? 2u : 3u ) : ( away.z > 0 ? 4u : 5u ) );\n"
	"\t\t\tuint tile = uint ( edge.y ) + face * 5u;\n"
	"\t\t\tfloat4x4 caster = float4x4 ( mesh_lamps [ tile ], mesh_lamps [ tile + 1u ], mesh_lamps [ tile + 2u ], mesh_lamps [ tile + 3u ] );\n"
	"\t\t\tfloat4 spot = mesh_lamps [ tile + 4u ];\n"
	"\t\t\tfloat4 by_lamp = caster * float4 ( probe, 1 );\n"
	"\t\t\tfloat2 tile_uv = float2 ( by_lamp.x / by_lamp.w * 0.5 + 0.5, 0.5 - by_lamp.y / by_lamp.w * 0.5 );\n"
	"\t\t\tfloat2 corner = spot.xy;\n"
	"\t\t\tfloat here = length ( away ) / place.w;\n"
	"\t\t\tfloat2 texel = tile_uv / spot.w - float2 ( 0.5 );\n"
	"\t\t\tfloat2 part = texel - floor ( texel );\n"
	"\t\t\tfloat open = 0;\n"
	"\t\t\tfor ( int dy = -1; dy <= 2; dy++ ) {\n"
	"\t\t\t\tfor ( int dx = -1; dx <= 2; dx++ ) {\n"
	"\t\t\t\t\tfloat2 at = clamp ( ( floor ( texel ) + float2 ( float ( dx ), float ( dy ) ) + float2 ( 0.5 ) ) * spot.w, float2 ( spot.w ), float2 ( 1.0 - spot.w ) );\n"
	"\t\t\t\t\tfloat nearest = sample_level ( mesh_lamp_shadow, mesh_shadow_filter, corner + at * spot.z, 0 ).r;\n"
	"\t\t\t\t\topen += lobes_open ( made, ( here - 0.004 - nearest ) * place.w, gap * 0.004, dot ( n, l ) ) * mesh_filter_share ( dx, part.x ) * mesh_filter_share ( dy, part.y );\n"
	"\t\t\t\t}\n"
	"\t\t\t}\n"
	"\t\t\treached = open / 9.0;\n"
	"\t\t}\n"
	"\t\tif ( open_traced >= 0.0 )\n"
	"\t\t\treached = min ( reached, open_traced );\n"
	"\t\telse if ( fade * reached > 0.0 && dot ( n, l ) > 0.0 )\n"
	"\t\t\treached *= mesh_contact ( lifted, l, min ( made_of.x, gap ), pixel_deep );\n"
	"\t\tif ( tint.w > 1.5 ) {\n"
	"\t\t\tbool curved = made_of.z > 0.5 && ( made_of.z < 1.5 || made_of.z > 2.5 );\n"
	"\t\t\tpanel_sums sums = panel_both ( n, seen, lobe, to_lamp, wide, high, curved );\n"
	"\t\t\tfloat2 share = abs ( float2 ( sums.matte.z, sums.shine.z ) ) * 0.15915494;\n"
	"\t\t\tfloat3 matte = float3 ( 1.0 );\n"
	"\t\t\tfloat3 shine = matte;\n"
	"\t\t\tfloat slot = made_of.y;\n"
	"\t\t\tif ( slot > 0.0 ) {\n"
	"\t\t\t\tpanel_sums shown = mesh_lampshade_quarters ( slot, n, seen, lobe, to_lamp, wide, high );\n"
	"\t\t\t\tmatte = shown.matte;\n"
	"\t\t\t\tshine = shown.shine;\n"
	"\t\t\t} else if ( slot < 0.0 ) {\n"
	"\t\t\t\tpanel_sums shown = mesh_lampshade_profile ( slot, n, seen, lobe, to_lamp, wide, high, aim, side.xyz, pixel_wide / max ( gap, 0.0001 ) );\n"
	"\t\t\t\tmatte = shown.matte;\n"
	"\t\t\t\tshine = shown.shine;\n"
	"\t\t\t}\n"
	"\t\t\tfloat3 usual = base.rgb * ( 1.0 - metal ) * ( float3 ( 1.0 ) - sheen ) * share.x * matte + shiny * share.y * shine;\n"
	"\t\t\tcolor += lobes_panel ( made, at, usual, n, smooth, seen, base.rgb, to_lamp, wide, high, curved, matte, tint.rgb * fade, reached );\n"
	"\t\t} else {\n"
	"\t\t\tfloat3 shining = tint.rgb * fade;\n"
	"\t\t\tif ( side.w != 0.0 )\n"
	"\t\t\t\tshining *= mesh_lampshade_lit ( side.w, -to_lamp, aim, side.xyz, pixel_wide );\n"
	"\t\t\tcolor += lobes_shade ( made, at, n, smooth, t, seen, l, base.rgb, metal, rough, again, shining, reached );\n"
	"\t\t}\n"
	"\t\tif ( among ) {\n"
	"\t\t\tcrowded += color - before;\n"
	"\t\t\tcolor = before;\n"
	"\t\t}\n"
	"\t}\n"
	"\tif ( crowd.a > 0.0 )\n"
	"\t\tcolor += crowded * clamp ( crowd.rgb, float3 ( 0.0 ), float3 ( 1.0 ) );\n"
	"\tif ( spreading )\n"
	"\t\treturn float4 ( color, made.soft_spread );\n"
	"\tif ( mesh_lamps [ 48u ].w > 0.5 && made.soft_spread > 0.0 && mesh_material.glass.w == 0.0 )\n"
	"\t\tcolor = max ( color + base.rgb * ( 1.0 - metal ) * made.soft / max ( max ( made.soft.r, max ( made.soft.g, made.soft.b ) ), 0.0001 ) * load ( mesh_spread, int2 ( from.position.xy ), 0 ).rgb, float3 ( 0.0 ) );\n"
	"\tcolor += glow;\n"
	"\treturn float4 ( met_fog ( color, from, mesh_material.glass.w > 1.5 || ( lit & 131072u ) != 0u ), base.a );\n"
	"}\n"
	"\n"
	"float4 mesh_surface ( mesh_to_pixel given ) {\n"
	"\tuint covered;\n"
	"\treturn mesh_surface_over ( given, 1u, covered );\n"
	"}\n"
	"\n"
	"pixel mesh_shown mesh_pixel ( mesh_to_pixel from ) {\n"
	"\tuint covered;\n"
	"\tfloat4 color = mesh_surface_over ( from, mesh_samples ( ), covered );\n"
	"\tmesh_shown out = mixing_shown ( color, from.world - mesh_camera.eye.xyz );\n"
	"\tout.covered = covered;\n"
	"\treturn out;\n"
	"}";

constinit const char* const graphics::mesh_line_source =
	"struct line_point {\n"
	"\tfloat3 position;\n"
	"\tfloat4 color;\n"
	"}\n"
	"\n"
	"[draw] uniform line_camera {\n"
	"\tfloat4x4 view_projection;\n"
	"}\n"
	"\n"
	"struct line_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat4 color;\n"
	"}\n"
	"\n"
	"float3 line_light ( float3 shown ) {\n"
	"\tfloat3 high = pow ( ( shown + float3 ( 0.055 ) ) / 1.055, float3 ( 2.4 ) );\n"
	"\treturn lerp ( high, shown / 12.92, step ( shown, float3 ( 0.04045 ) ) );\n"
	"}\n"
	"\n"
	"vertex line_to_pixel line_vertex ( line_point point ) {\n"
	"\tline_to_pixel out;\n"
	"\tout.position = line_camera.view_projection * float4 ( point.position, 1 );\n"
	"\tout.color = float4 ( line_light ( point.color.rgb ), point.color.a );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 line_pixel ( line_to_pixel from ) {\n"
	"\treturn from.color;\n"
	"}";

void graphics::meshes_ring_write ( const mesh_light& light, int32_t ring, float* matrix, float* knobs ) {

	float texel = shadows_ring_span ( light, ring ) * 2.0f / static_cast < float > ( light.ring_size );

	stock::bytes_copy ( matrix, light.shadow_matrices [ ring ], 64 );
	knobs [ 0 ] = texel;
	knobs [ 1 ] = texel / shadows_ring_depth ( light, ring );
	knobs [ 2 ] = shadows_ring_span ( light, ring ) / shadows_ring_reach ( light, ring );
	knobs [ 3 ] = 1.0f / static_cast < float > ( light.ring_size );

}

void graphics::meshes_rings_head ( const mesh_light& light, float* out ) {

	float* sheet = out + ( MESH_LIGHT_RINGS_SHEET - MESH_LIGHT_RINGS_FAR ) * 4;

	for ( int32_t i = 0; i < MESH_LIGHT_RINGS_FLOATS; i++ )
		out [ i ] = 0.0f;

	if ( !light.sun_shadows || !light.shadow_ready )
		return;

	for ( int32_t c = MESH_RINGS_NEAR; c < light.rings; c++ )
		meshes_ring_write ( light, c, out + ( c - MESH_RINGS_NEAR ) * 20, out + ( c - MESH_RINGS_NEAR ) * 20 + 16 );

	sheet [ 0 ] = 1.0f / static_cast < float > ( shadows_across ( light.rings ) );
	sheet [ 1 ] = 1.0f / static_cast < float > ( shadows_down ( light.rings ) );
	sheet [ 2 ] = static_cast < float > ( shadows_across ( light.rings ) );

}

void graphics::meshes_light_head ( const mesh_light& light, float* out ) {

	for ( int32_t i = 0; i < MESH_LIGHT_HEAD_BYTES / 4; i++ )
		out [ i ] = 0.0f;

	out [ MESH_LIGHT_SETUP * 4 + 3 ] = light.lamp_shadows_ready ? 1.0f : 0.0f;
	out [ MESH_LIGHT_OUTPUT * 4 ] = static_cast < float > ( light.output );
	out [ MESH_LIGHT_OUTPUT * 4 + 1 ] = light.output_scale;
	out [ MESH_LIGHT_TIME * 4 + 3 ] = light.time;
	out [ MESH_LIGHT_LAYERS * 4 + 3 ] = meshes_layers ( light.sun_layers );

	for ( int32_t i = 0; i < 3; i++ )
		out [ ( MESH_LIGHT_SH + i ) * 4 + 3 ] = static_cast < float > ( light.origin [ i ] );

	for ( int32_t i = 0; i < 4; i++ )
		out [ ( MESH_LIGHT_OUTPUT + 1 ) * 4 + i ] = light.output_axis [ i ];

	if ( light.sky ) {

		for ( int32_t i = 0; i < 3; i++ ) {

			out [ MESH_LIGHT_SKY * 4 + i ] = light.sky_top [ i ];
			out [ ( MESH_LIGHT_SKY + 1 ) * 4 + i ] = light.sky_horizon [ i ];
			out [ ( MESH_LIGHT_SKY + 2 ) * 4 + i ] = light.sky_ground [ i ];

		}

		out [ MESH_LIGHT_SKY * 4 + 3 ] = light.sky_light;
		out [ ( MESH_LIGHT_SKY + 1 ) * 4 + 3 ] = 1.0f;

	}

	if ( !light.sun_shadows || !light.shadow_ready )
		return;

	for ( int32_t c = 0; c < stock::min ( light.rings, MESH_RINGS_NEAR ); c++ )
		meshes_ring_write ( light, c, out + c * 16, out + ( MESH_LIGHT_RING_KNOBS + c ) * 4 );

	out [ MESH_LIGHT_SETUP * 4 + 1 ] = static_cast < float > ( light.rings );
	out [ MESH_LIGHT_SETUP * 4 + 2 ] = 1.0f / stock::max ( light.ring_blend, 0.0001f );

}

bool graphics::meshes_solid_here ( const mesh_drawer& drawer, const mesh_item& item, bool casters_only ) {

	return ( !casters_only || stays_casts ( drawer, item ) ) && item.file.empty ( ) && !item.sheet.get ( ) && !meshes_apart ( item ) && !meshes_carded ( drawer, item, casters_only ) && item.blend == MESH_BLEND_OPAQUE;

}

int32_t graphics::meshes_instances_write ( mesh_drawer& drawer, const mesh_item* items, int32_t count, bool casters_only, int32_t* firsts, int32_t* counts, int64_t& offset ) {

	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( count ) * MESH_INSTANCE_BYTES, offset );
	int32_t written = 0;

	if ( !into )
		return -1;

	for ( int32_t shape = 0; shape < SOLIDS_COUNT; shape++ ) {

		firsts [ shape ] = written;

		for ( int32_t i = 0; i < count; i++ ) {

			if ( static_cast < int32_t > ( items [ i ].shape ) != shape || !meshes_solid_here ( drawer, items [ i ], casters_only ) )
				continue;

			mesh_instance made = meshes_instance ( items [ i ] );

			made.surface [ 2 ] = 0.0f;
			made.surface [ 3 ] = 0.0f;
			stock::bytes_copy ( into + static_cast < int64_t > ( written++ ) * MESH_INSTANCE_BYTES, &made, MESH_INSTANCE_BYTES );

		}

		counts [ shape ] = written - firsts [ shape ];

	}

	return written;

}

bool graphics::meshes_draw_solids ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, bool casters_only ) {

	int32_t firsts [ SOLIDS_COUNT ] = { };
	int32_t counts [ SOLIDS_COUNT ] = { };
	int64_t offset = 0;

	if ( count <= 0 )
		return true;

	if ( !casters_only && drawer.eclipse.moving )
		return bodies_draw ( drawer, list, items, true );

	bool fine = meshes_instances_write ( drawer, items, count, casters_only, firsts, counts, offset ) >= 0 && gpu::vertices_set ( list, 1, drawer.instances.buffer, offset );

	for ( int32_t shape = 0; fine && shape < SOLIDS_COUNT; shape++ ) {

		const solid_range& range = drawer.solids.ranges [ 0 ] [ shape ];

		if ( counts [ shape ] == 0 )
			continue;

		fine = gpu::draw_indexed ( list, range.index_count, counts [ shape ], range.first_index, 0, firsts [ shape ] );
		drawer.draws++;

	}

	return fine;

}

stock::text graphics::meshes_path ( const mesh_drawer& drawer, const stock::text& given ) {

	stock::text path = pictures_owner_file ( given );

	return stock::path_is_absolute ( path ) || drawer.content_root.empty ( ) ? path : stock::path_join ( drawer.content_root, path );

}

int32_t graphics::meshes_picture_file ( mesh_drawer& drawer, stock::name path, bool shown, models::material_packing how, bool fixed ) {

	for ( int32_t i = 0; i < drawer.picture_files.count ( ); i++ ) {

		mesh_picture_slot& one = drawer.picture_files [ i ];

		if ( one.path != path || one.shown != shown )
			continue;

		one.how = stock::max ( one.how, how );
		one.fixed = one.fixed || fixed;
		one.used = drawer.turn;

		return one.failed ? -1 : i;

	}

	if ( path.empty ( ) || living_live ( path ) )
		return -1;

	if ( drawer.picture_files.count ( ) >= MESH_PICTURE_FILES_MOST ) {

		notes_limit ( drawer.said, MESH_PICTURE_FILES_MOST, "picture files" );

		return -1;

	}

	mesh_picture_slot made;

	made.path = path;
	made.shown = shown;
	made.how = how;
	made.fixed = fixed;
	made.used = drawer.turn;
	drawer.picture_files.push ( stock::move ( made ) );

	return drawer.picture_files.count ( ) - 1;

}

bool graphics::meshes_picture_used ( const mesh_drawer& drawer, stock::name path ) {

	for ( const mesh_picture_slot& one : drawer.picture_files )
		if ( one.path == path && one.shown && drawer.turn - one.used < 2 )
			return true;

	return false;

}

bool graphics::meshes_live_wanted ( const mesh_drawer& drawer, stock::name path, uint64_t version ) {

	for ( const mesh_picture_slot& one : drawer.picture_files )
		if ( one.path == path && one.shown && one.live_version != version )
			return true;

	return false;

}

void graphics::meshes_live ( mesh_drawer& drawer, stock::name path, int32_t width, int32_t height, const stock::list < stock::list < uint8_t > >& levels, uint64_t version ) {

	for ( mesh_picture_slot& one : drawer.picture_files ) {

		if ( !( one.path == path ) || !one.shown || one.live_version == version )
			continue;

		one.live = levels;
		one.live_levels = levels.count ( );
		one.live_version = version;
		one.live_width = width;
		one.live_height = height;
		one.failed = false;

	}

}

void graphics::meshes_live_pieces ( mesh_drawer& drawer, stock::name path, int32_t width, int32_t height, int32_t levels, const stock::list < live_piece >& pieces, uint64_t version ) {

	for ( mesh_picture_slot& one : drawer.picture_files ) {

		if ( !( one.path == path ) || !one.shown )
			continue;

		one.pieces = pieces;
		one.live.clear ( );
		one.live_version = version;
		one.live_width = width;
		one.live_height = height;
		one.live_levels = levels;
		one.failed = false;

	}

}

bool graphics::meshes_live_texture ( mesh_drawer& drawer, mesh_picture_slot& one ) {

	gpu::texture_desc desc;

	if ( one.texture.value && one.kept_width == one.live_width && one.kept_height == one.live_height && one.kept_levels == one.live_levels )
		return true;

	if ( one.texture.value )
		gpu::texture_destroy ( drawer.on, one.texture );

	desc.width = one.live_width;
	desc.height = one.live_height;
	desc.mips = one.live_levels;
	desc.pixels = gpu::format::RGBA8_SRGB;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
	desc.name = "film picture";
	one.texture = gpu::texture_make ( drawer.on, desc );
	one.kept_width = one.live_width;
	one.kept_height = one.live_height;
	one.kept_levels = one.live_levels;

	return one.texture.value != 0;

}

bool graphics::meshes_live_upload ( mesh_drawer& drawer, gpu::commands list, mesh_picture_slot& one ) {

	bool sent = meshes_live_texture ( drawer, one );

	for ( int32_t i = 0; sent && i < one.live.count ( ); i++ )
		sent = gpu::upload_to_texture ( list, one.texture, i, 0, one.live [ i ].data ( ), stock::max ( one.live_width >> i, 1 ) * 4 );

	for ( int32_t i = 0; sent && i < one.pieces.count ( ); i++ )
		sent = pieces_upload ( drawer.on, list, one.texture, one.live_width, one.live_height, one.live_levels, one.pieces [ i ] );

	one.live.clear ( );
	one.pieces.clear ( );
	one.uploaded = sent;
	one.failed = !sent;

	return sent;

}

gpu::texture graphics::meshes_picture_found ( const mesh_drawer& drawer, stock::name path, bool shown ) {

	if ( living_live ( path ) )
		return living_found ( drawer, stock::text ( path.get ( ) ) );

	for ( const mesh_picture_slot& one : drawer.picture_files )
		if ( one.path == path && one.shown == shown )
			return one.uploaded ? one.texture : gpu::texture ( );

	return gpu::texture ( );

}

bool graphics::meshes_pictures_upload ( mesh_drawer& drawer, gpu::commands list ) {

	meshes_packs_take ( drawer, list );

	for ( mesh_picture_slot& one : drawer.picture_files ) {

		if ( !one.live.empty ( ) || !one.pieces.empty ( ) ) {

			meshes_live_upload ( drawer, list, one );
			continue;

		}

		if ( one.failed || ( one.uploaded && ( one.live_version != 0 || rations_settled ( drawer, one ) ) ) )
			continue;

		tools::mark_scope loading ( one.path.get ( ), tools::mark_group::LOAD );
		slice_spec sliced;

		if ( slices_spec ( stock::text ( one.path.get ( ) ), sliced ) ) {

			image::picture cut;

			drawer.loads++;
			one.made = one.how;
			one.fewer = drawer.fewer [ static_cast < int32_t > ( one.group ) ];
			meshes_picture_drop ( drawer, one.texture );

			if ( slices_make ( drawer.content_root, sliced, cut, one.problem ) ) {

				cut.srgb = one.shown;
				one.texture = meshes_picture_plain ( drawer, list, cut );

			}

			one.uploaded = one.texture.value != 0;
			one.failed = !one.uploaded;
			notes_say ( drawer.said, one.problem );

			continue;

		}

		stock::text full = meshes_path ( drawer, stock::text ( one.path.get ( ) ) );

		if ( full.find ( "#" ) > 0 && !content::mounting_exists ( full ) ) {

			picture_load cut;
			image::picture whole;

			drawer.loads++;
			one.made = one.how;
			meshes_picture_drop ( drawer, one.texture );

			if ( pictures_load ( full, PICTURES_FULL_SIDE, cut.width, cut.height, cut.pixels, &one.problem ) && whole.create ( cut.width, cut.height, image::layout::RGBA8 ) && whole.bytes ( ) == cut.pixels.count ( ) ) {

				stock::bytes_copy ( whole.pixels, cut.pixels.data ( ), whole.bytes ( ) );
				whole.srgb = one.shown;
				one.texture = meshes_picture_plain ( drawer, list, whole );

			}

			one.uploaded = one.texture.value != 0;
			one.failed = !one.uploaded;
			notes_say ( drawer.said, one.problem );

			continue;

		}

		models::model_image read;
		void* data = nullptr;
		content::held_state held = content::holding_take ( full, data, drawer.patient );

		if ( held == content::held_state::WAITING )
			continue;

		image::picture plain;
		bool ready = false;

		drawer.loads++;
		one.made = one.how;
		one.fewer = drawer.fewer [ static_cast < int32_t > ( one.group ) ];
		one.held = held == content::held_state::READY;
		meshes_picture_drop ( drawer, one.texture );

		if ( data ) {

			picture_load* taken = static_cast < picture_load* > ( data );

			ready = plain.create ( taken->width, taken->height, image::layout::RGBA8 ) && plain.bytes ( ) == taken->pixels.count ( );

			if ( ready )
				stock::bytes_copy ( plain.pixels, taken->pixels.data ( ), plain.bytes ( ) );

			plain.srgb = one.shown;
			stock::destroy ( taken );

		}

		if ( content::kinds_of ( full ) == content::asset_kind::FILM ) {

			picture_load poster;

			if ( films::reader_poster ( full, poster.width, poster.height, poster.pixels ) && plain.create ( poster.width, poster.height, image::layout::RGBA8 ) && plain.bytes ( ) == poster.pixels.count ( ) ) {

				stock::bytes_copy ( plain.pixels, poster.pixels.data ( ), plain.bytes ( ) );
				plain.srgb = one.shown;
				one.texture = meshes_picture_plain ( drawer, list, plain );

			}

			one.uploaded = one.texture.value != 0;
			one.failed = !one.uploaded;
			continue;

		}

		if ( !content::mounting_fits ( full, DECODING_FILE_MOST, "a picture", one.problem ) ) {

			one.failed = true;
			notes_say ( drawer.said, one.problem );

			continue;

		}

		if ( content::mounting_load ( full, read.bytes ) != os::file_error::NONE ) {

			one.failed = true;
			one.problem = stock::text ( stock::writer ( ).add ( "the picture " ).add ( one.path.get ( ) ).add ( " cannot be read" ).get ( ) );

			continue;

		}

		image::picture facts;

		image::pressed_facts ( read.bytes.data ( ), read.bytes.count ( ), facts );
		plain.mips = facts.mips;
		one.whole = facts.whole;
		one.group = facts.group;
		one.fewer = rations_wanted ( drawer, one );
		drawer.rations.asking = one.uploaded || drawer.rules.pictures <= 0 ? RATIONS_WHOLE : one.ration.across;
		drawer.rations.sent = ration_ask ( );
		one.texture = meshes_picture ( drawer, list, read, one.shown, one.how, one.packing, one.fewer, ready ? &plain : nullptr );
		drawer.rations.asking = RATIONS_WHOLE;
		one.ration.pixels = drawer.rations.sent.pixels;
		one.ration.width = drawer.rations.sent.width;
		one.ration.height = drawer.rations.sent.height;
		one.ration.levels = drawer.rations.sent.levels;
		one.ration.given = stock::max ( one.ration.given, drawer.rations.sent.given );
		one.fewer = stock::max ( one.fewer, drawer.rations.sent.given );
		one.uploaded = one.texture.value != 0;
		one.failed = !one.uploaded;

		if ( one.failed )
			one.problem = stock::text ( stock::writer ( ).add ( "the picture " ).add ( one.path.get ( ) ).add ( " is not a picture Lathe reads" ).get ( ) );

		notes_say ( drawer.said, one.problem );

	}

	return true;

}

float graphics::meshes_cut ( const mesh_item& of, float cutout ) {

	return of.blend == MESH_BLEND_OPAQUE && cutout <= 0.0f ? MESH_CUT_SOLID : cutout;

}

graphics::mesh_instance graphics::meshes_instance ( const mesh_item& from ) {

	const float low [ 3 ] = { -0.5f, -0.5f, -0.5f };
	const float high [ 3 ] = { 0.5f, 0.5f, 0.5f };
	mesh_instance made;

	stock::bytes_copy ( made.model, from.model, 64 );
	stock::bytes_copy ( made.color, from.color, 16 );
	stock::bytes_copy ( made.glow, from.glow, 12 );
	stock::bytes_copy ( made.own, from.own, 16 );
	made.surface [ 0 ] = from.metal;
	made.surface [ 1 ] = from.rough;
	made.surface [ 2 ] = 1.0f;
	made.surface [ 3 ] = meshes_cut ( from, from.cutout );
	made.lit [ 0 ] = meshes_lit ( from );
	made.lit [ 2 ] = static_cast < float > ( from.baked + 1 );
	made.lit [ 3 ] = from.baked_strength;
	liquids_fill ( from, low, high, made );

	return made;

}

bool graphics::meshes_apart ( const mesh_item& item ) {

	return item.liquid || !item.material.empty ( ) || !item.picture.empty ( );

}

bool graphics::meshes_carded ( const mesh_drawer& drawer, const mesh_item& item, bool casters_only ) {

	return drawer.carding && item.look >= 0 && !casters_only;

}

bool graphics::meshes_paint ( mesh_drawer& drawer, gpu::commands list, const mesh_item& item ) {

	int32_t paint = materials_paint ( drawer, item.material );

	return item.liquid ? liquids_use ( drawer, list, paint, drawer.opaque, liquid_faces::ALL ) : paints_use ( drawer, list, paint, drawer.opaque );

}

bool graphics::meshes_picture_here ( const mesh_drawer& drawer, const mesh_item& item, bool casters_only ) {

	return item.file.empty ( ) && !item.sheet.get ( ) && meshes_apart ( item ) && !meshes_carded ( drawer, item, casters_only ) && materials_blend ( drawer, item ) == MESH_BLEND_OPAQUE && ( casters_only ? stays_casts ( drawer, item ) && !reliefs_deep ( drawer, item ) : !reliefs_item ( item ) );

}

bool graphics::meshes_draw_pictures ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, bool casters_only ) {

	int32_t wanted = 0;

	for ( int32_t i = 0; i < count; i++ )
		if ( items [ i ].file.empty ( ) && !items [ i ].sheet.get ( ) && meshes_apart ( items [ i ] ) && !meshes_carded ( drawer, items [ i ], casters_only ) )
			wanted++;

	if ( wanted == 0 )
		return true;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( wanted ) * MESH_INSTANCE_BYTES, offset );
	int32_t written = 0;
	bool fine = into != nullptr && gpu::vertices_set ( list, 0, drawer.points, 0 ) && gpu::vertices_set ( list, 1, drawer.instances.buffer, offset ) && gpu::indices_set ( list, drawer.indices, 0, true );

	for ( int32_t i = 0; fine && i < count; i++ ) {

		const mesh_item& one = items [ i ];

		if ( !meshes_picture_here ( drawer, one, casters_only ) )
			continue;

		gpu::bind_set look = meshes_item_set ( drawer, one, casters_only );

		if ( !look.value )
			continue;

		const solid_range& range = drawer.solids.ranges [ 0 ] [ static_cast < int32_t > ( one.shape ) ];
		mesh_instance made = meshes_instance ( one );

		wind_place ( drawer, one, -0.5f, one.shape == solid::PLANE ? -0.5f : 0.5f, made );
		stock::bytes_copy ( into + static_cast < int64_t > ( written ) * MESH_INSTANCE_BYTES, &made, MESH_INSTANCE_BYTES );
		fine = ( casters_only ? holes_use ( drawer, list, one.material, hole_kind::MESH ) : meshes_paint ( drawer, list, one ) ) && gpu::bind_set_use ( list, 2, look ) && bodies_draw_one ( drawer, list, casters_only ? -1 : i, 0, range.index_count, range.first_index, 1, drawer.instances.buffer, offset, MESH_INSTANCE_BYTES, written );
		written++;

	}

	return fine;

}

gpu::bind_set graphics::meshes_item_set ( mesh_drawer& drawer, const mesh_item& item, bool casters_only ) {

	const material_slot* look = materials_find ( drawer, item.material );

	if ( look )
		return materials_set ( drawer, item.material, casters_only );

	gpu::texture picture = item.picture.empty ( ) ? ( item.round ? drawer.dot : drawer.white ) : meshes_picture_found ( drawer, item.picture );

	if ( !picture.value )
		return gpu::bind_set ( );

	const gpu::texture pictures [ MESH_MATERIAL_PICTURES ] = { picture, drawer.flat, drawer.white, item.bright ? picture : drawer.white, drawer.white };

	gpu::sampler filter = meshes_filter ( drawer, item.picture, false, casters_only );

	return casters_only ? shadows_material ( drawer, picture, drawer.plain_values, filter ) : meshes_material_set ( drawer, pictures, drawer.plain_values, filter );

}

int32_t graphics::meshes_file ( mesh_drawer& drawer, stock::name path, bool passing ) {

	for ( int32_t i = 0; i < drawer.files.count ( ); i++ ) {

		if ( !( drawer.files [ i ].path == path ) )
			continue;

		drawer.files [ i ].used = drawer.turn;
		drawer.files [ i ].passing = drawer.files [ i ].passing && passing;

		return drawer.files [ i ].failed ? -1 : i;

	}

	int32_t at = drawer.files.count ( ) < MESH_FILES_MOST ? drawer.files.count ( ) : meshes_file_spare ( drawer );

	if ( path.empty ( ) )
		return -1;

	if ( at < 0 ) {

		notes_limit ( drawer.said, MESH_FILES_MOST, "model files" );

		return -1;

	}

	mesh_model_slot made;
	void* data = nullptr;
	content::held_state held = content::holding_take ( meshes_path ( drawer, stock::text ( path.get ( ) ) ), data, drawer.patient );

	if ( held == content::held_state::WAITING )
		return -1;

	if ( data ) {

		models::model* taken = static_cast < models::model* > ( data );

		made.data = stock::move ( *taken );
		stock::destroy ( taken );

	}

	made.path = path;
	made.used = drawer.turn;
	made.held = held == content::held_state::READY;
	made.passing = passing;
	meshes_file_fill ( drawer, made );

	if ( at < drawer.files.count ( ) ) {

		meshes_file_drop ( drawer, drawer.files [ at ] );
		drawer.files [ at ] = stock::move ( made );

	} else {

		drawer.files.push ( stock::move ( made ) );

	}

	return drawer.files [ at ].failed ? -1 : at;

}

void graphics::meshes_follow ( mesh_drawer& drawer ) {

	int64_t changes = content::holding_changes ( );
	bool changed = changes != drawer.held_seen;

	drawer.held_seen = changes;
	drawer.turn++;

	for ( int32_t i = drawer.files.count ( ) - 1; i >= 0; i-- ) {

		mesh_model_slot& one = drawer.files [ i ];

		if ( changed ) {

			stock::text full = meshes_path ( drawer, stock::text ( one.path.get ( ) ) );
			content::held_state held = content::holding_state ( full );

			if ( held == content::held_state::READY && !one.held && !one.failed )
				content::holding_settle ( full );

			one.spare = held == content::held_state::ABSENT && ( one.held || one.spare );
			one.held = held != content::held_state::ABSENT;

		}

		if ( !( one.spare || ( one.passing && !one.held ) ) || drawer.turn - one.used < HOLDING_IDLE )
			continue;

		meshes_file_drop ( drawer, one );
		drawer.files.remove ( i );

	}

	for ( int32_t i = drawer.picture_files.count ( ) - 1; i >= 0; i-- ) {

		mesh_picture_slot& one = drawer.picture_files [ i ];

		if ( changed ) {

			stock::text full = meshes_path ( drawer, stock::text ( one.path.get ( ) ) );
			content::held_state held = content::holding_state ( full );

			if ( held == content::held_state::READY && one.uploaded && !one.held )
				content::holding_settle ( full );

			if ( held == content::held_state::ABSENT && one.held )
				one.used = drawer.turn;

			one.spare = held == content::held_state::ABSENT && ( one.held || one.spare );
			one.held = held != content::held_state::ABSENT;

		}

		if ( one.spare && drawer.turn - one.used == HOLDING_IDLE - 1 )
			materials_claim ( drawer );

		if ( !one.spare || drawer.turn - one.used < HOLDING_IDLE )
			continue;

		meshes_picture_drop ( drawer, one.texture );
		drawer.picture_files.remove ( i );

	}

}

void graphics::meshes_file_fill ( mesh_drawer& drawer, mesh_model_slot& made ) {

	bool water = waters_grid_is ( made.path );

	if ( water )
		waters_grid ( made.data );

	made.failed = made.data.vertices.empty ( ) && !models::model_load ( meshes_path ( drawer, stock::text ( made.path.get ( ) ) ), made.data, made.problem );

	if ( made.failed )
		notes_say ( drawer.said, stock::writer ( ).add ( made.path.get ( ) ).add ( ": " ).add ( made.problem ).take ( ) );

	if ( made.failed )
		return;

	if ( !water ) {

		models::cores_find ( made.data, made.cores );
		models::coarsening_levels ( made.data );

	}

	meshes_file_make ( drawer, made );

}

void graphics::meshes_file_make ( mesh_drawer& drawer, mesh_model_slot& made ) {

	gpu::buffer_desc points;
	gpu::buffer_desc indices;

	points.size = static_cast < int64_t > ( made.data.vertices.count ( ) ) * SOLIDS_POINT_BYTES;
	points.uses = GPU_BUFFER_VERTEX | GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET | GPU_BUFFER_COPY_SOURCE;
	points.name = "model points";
	indices.size = static_cast < int64_t > ( made.data.indices.count ( ) ) * 4;
	indices.uses = GPU_BUFFER_INDEX | GPU_BUFFER_COPY_TARGET | GPU_BUFFER_COPY_SOURCE;
	indices.name = "model indices";
	made.points = gpu::buffer_make ( drawer.on, points );
	made.indices = gpu::buffer_make ( drawer.on, indices );
	made.parts = made.data.parts;
	made.nodes = made.data.nodes;
	made.clips = made.data.clips;
	made.skins = made.data.skins;
	models::boxes_fill ( made.data, made.boxes );
	meshes_file_flesh ( drawer, made );
	stock::bytes_copy ( made.low, made.data.low, 12 );
	stock::bytes_copy ( made.high, made.data.high, 12 );
	skinning_file_fill ( drawer.skinned, made.skinning, made.data );
	made.failed = !made.points.value || !made.indices.value || ( !made.data.binds.empty ( ) && !made.data.skins.empty ( ) && !made.skinning.skinned );

}

void graphics::meshes_file_flesh ( mesh_drawer& drawer, mesh_model_slot& made ) {

	int32_t total = models::model_weight_firsts ( made.nodes, made.weight_firsts );
	stock::list < uint8_t > bytes;
	models::flesh flesh;
	stock::text why;

	if ( made.data.binds.empty ( ) || content::mounting_load ( models::flesh_path ( meshes_path ( drawer, stock::text ( made.path.get ( ) ) ) ), bytes ) != os::file_error::NONE )
		return;

	if ( !models::flesh_load ( bytes.data ( ), bytes.count ( ), made.data, flesh, why ) )
		return;

	models::flesh_joints ( flesh, made.nodes, made.flesh_joints );
	models::flesh_morphs ( flesh, made.nodes.count ( ), made.data.morphs );
	made.weight_firsts.push ( total );
	made.flesh = stock::move ( flesh );

}

void graphics::meshes_file_drop ( mesh_drawer& drawer, mesh_model_slot& one ) {

	if ( one.points.value )
		gpu::buffer_destroy ( drawer.on, one.points );

	if ( one.indices.value )
		gpu::buffer_destroy ( drawer.on, one.indices );

	skinning_file_drop ( drawer.skinned, one.skinning );
	flakes_drop ( drawer, one );

	for ( gpu::texture& picture : one.pictures )
		meshes_picture_drop ( drawer, picture );

}

int32_t graphics::meshes_file_spare ( const mesh_drawer& drawer ) {

	int32_t found = -1;

	for ( int32_t i = 0; i < drawer.files.count ( ); i++ )
		if ( drawer.files [ i ].used < drawer.turn && ( models::outfits_is ( stock::text ( drawer.files [ i ].path.get ( ) ) ) || models::trees_is ( stock::text ( drawer.files [ i ].path.get ( ) ) ) || models::lands_is ( stock::text ( drawer.files [ i ].path.get ( ) ) ) ) && ( found < 0 || drawer.files [ i ].used < drawer.files [ found ].used ) )
			found = i;

	return found;

}

int32_t graphics::meshes_reload ( mesh_drawer& drawer, const stock::text& path ) {

	stock::text wanted = stock::path_normalize ( path );
	int32_t done = materials_reload ( drawer, wanted ) + lampshades_reload ( drawer, wanted ) + living_reload ( drawer, wanted ) + herding_reload ( drawer, wanted ) + shifting_reload ( drawer, wanted ) + showing_reload ( drawer, wanted ) + stowing_reload ( drawer, wanted );

	for ( int32_t i = drawer.files.count ( ) - 1; i >= 0; i-- ) {

		mesh_model_slot& one = drawer.files [ i ];
		stock::text full = stock::path_normalize ( meshes_path ( drawer, stock::text ( one.path.get ( ) ) ) );

		if ( !( full == wanted ) && !( models::flesh_path ( full ) == wanted ) && !models::outfits_rests_on ( full, wanted ) && !models::picking_rests_on ( full, wanted ) && !models::trees_rests_on ( full, wanted ) && !models::lands_rests_on ( full, wanted ) )
			continue;

		meshes_file_drop ( drawer, one );

		if ( one.passing && drawer.turn - one.used > 1 ) {

			drawer.files.remove ( i );
			continue;

		}

		mesh_model_slot fresh;

		fresh.path = one.path;
		fresh.used = one.used;
		fresh.held = one.held;
		fresh.passing = one.passing;
		one = stock::move ( fresh );
		meshes_file_fill ( drawer, one );
		done++;

	}

	for ( mesh_picture_slot& one : drawer.picture_files ) {

		if ( !( stock::path_normalize ( meshes_path ( drawer, stock::text ( one.path.get ( ) ) ) ) == wanted ) )
			continue;

		meshes_picture_drop ( drawer, one.texture );
		one.packing = stock::text ( );
		one.kept_width = 0;
		one.live_version = 0;
		one.failed = false;
		one.uploaded = false;
		one.problem = stock::text ( );
		done++;

	}

	for ( material_slot& one : drawer.looks )
		if ( done > 0 && one.finished )
			materials_fill ( drawer, one );

	if ( done > 0 )
		drawer.loads++;

	return done;

}

int32_t graphics::meshes_file_find ( const mesh_drawer& drawer, stock::name path ) {

	for ( int32_t i = 0; i < drawer.files.count ( ); i++ )
		if ( drawer.files [ i ].path == path )
			return drawer.files [ i ].failed || !drawer.files [ i ].uploaded ? -1 : i;

	return -1;

}

bool graphics::meshes_files_upload ( mesh_drawer& drawer, gpu::commands list ) {

	bool fine = true;

	for ( mesh_model_slot& one : drawer.files ) {

		if ( one.failed || one.uploaded )
			continue;

		stock::list < float > points;

		points.resize ( one.data.vertices.count ( ) * MESH_POINT_FLOATS );

		for ( int32_t v = 0; v < one.data.vertices.count ( ); v++ )
			meshes_point_write ( one.data.vertices [ v ], points.data ( ) + static_cast < int64_t > ( v ) * MESH_POINT_FLOATS );

		for ( int32_t p = 0; p < one.data.images.count ( ); p++ ) {

			stock::text packing;

			one.pictures.push ( meshes_picture ( drawer, list, one.data.images [ p ], meshes_parts_show ( one.parts, p ), models::material_packing::FINE, packing, drawer.fewer [ 0 ], nullptr, meshes_parts_cut ( one.parts, p ) ) );
			one.packing.push ( stock::move ( packing ) );

		}

		one.uploaded = gpu::upload_to_buffer ( list, one.points, 0, points.data ( ), static_cast < int64_t > ( points.count ( ) ) * 4 ) && gpu::upload_to_buffer ( list, one.indices, 0, one.data.indices.data ( ), static_cast < int64_t > ( one.data.indices.count ( ) ) * 4 ) && skinning_file_upload ( drawer.skinned, one.skinning, list, one.data, points );
		one.failed = !one.uploaded;
		one.spread = one.data.vertices.empty ( ) ? RATIONS_WHOLE : rations_spread ( one.data.vertices [ 0 ].position, one.data.vertices [ 0 ].uv, sizeof ( one.data.vertices [ 0 ] ), one.data.indices.data ( ), one.data.indices.count ( ) );
		trims_keep ( drawer, one, points );
		flakes_put ( drawer, list, one );
		one.data = models::model ( );
		drawer.loads++;
		fine = fine && one.uploaded;

	}

	return fine;

}

bool graphics::meshes_file_here ( const mesh_drawer& drawer, const mesh_item& item, bool casters_only, int32_t blend, int32_t& slot ) {

	slot = -1;

	if ( !item.file.empty ( ) && !item.sheet.get ( ) && !meshes_carded ( drawer, item, casters_only ) && ( !casters_only || stays_casts ( drawer, item ) ) && materials_blend ( drawer, item ) == blend )
		slot = meshes_file_find ( drawer, item.file );

	return slot >= 0;

}

void graphics::meshes_part_pictures ( const mesh_drawer& drawer, const mesh_model_slot& file, const models::model_part& part, gpu::texture* out ) {

	out [ 0 ] = meshes_file_picture ( file, part.image, drawer.white );
	out [ 1 ] = meshes_file_picture ( file, part.bumps, drawer.flat );
	out [ 2 ] = meshes_file_picture ( file, part.finish, drawer.white );
	out [ 3 ] = meshes_file_picture ( file, part.glow_image, drawer.white );
	out [ 4 ] = meshes_file_picture ( file, part.shade_image, drawer.white );

}

bool graphics::meshes_part_look ( mesh_drawer& drawer, const mesh_model_slot& file, const models::model_part& part, const mesh_item& item, bool casters_only, mesh_part_look& out ) {

	const material_slot* look = materials_find ( drawer, item.material );

	if ( look ) {

		const float surface [ 4 ] = { 1.0f, 1.0f, 1.0f, 0.0f };

		stock::bytes_copy ( out.color, item.color, 16 );
		stock::bytes_copy ( out.surface, surface, 16 );
		stock::bytes_zero ( out.glow, 16 );
		out.set = materials_set ( drawer, item.material, casters_only );

		return out.set.value != 0;

	}

	const float surface [ 4 ] = { item.own_finish ? item.metal : part.metal, item.own_finish ? item.rough : part.rough, item.own_finish ? 0.0f : part.bumps >= 0 ? part.bump_scale : 1.0f, meshes_cut ( item, part.cutout ) };
	const float glow [ 4 ] = { part.glow [ 0 ], part.glow [ 1 ], part.glow [ 2 ], part.shade_image >= 0 ? part.shade_strength : 0.0f };

	out.painted = part.image >= 0;
	out.lamps = part.glow_image >= 0;

	for ( int32_t c = 0; c < 4; c++ )
		out.color [ c ] = item.color [ c ] * part.color [ c ];

	stock::bytes_copy ( out.surface, surface, 16 );
	stock::bytes_copy ( out.glow, glow, 16 );

	if ( casters_only ) {

		out.set = shadows_material ( drawer, part.cutout > 0.0f ? meshes_file_picture ( file, part.image, drawer.white ) : drawer.white, drawer.plain_values, drawer.slant_filters [ 0 ] );

		return out.set.value != 0;

	}

	gpu::texture pictures [ MESH_MATERIAL_PICTURES ];

	meshes_part_pictures ( drawer, file, part, pictures );
	out.thin = part.thin && !item.liquid && materials_blend ( drawer, item ) == MESH_BLEND_OPAQUE ? meshes_thin ( drawer ) : -1;
	out.set = meshes_material_set ( drawer, pictures, out.thin < 0 ? drawer.plain_values : part.cards ? drawer.card_values : drawer.thin_values, drawer.picture_filter, out.thin );

	return out.set.value != 0;

}

models::material graphics::meshes_thin_look ( ) {

	models::material look;

	for ( float& share : look.through )
		share = MODEL_THIN_THROUGH;

	return look;

}

int32_t graphics::meshes_thin ( mesh_drawer& drawer ) {

	if ( drawer.thin >= 0 )
		return drawer.thin;

	int32_t at = paints_file ( drawer, meshes_thin_look ( ) );

	drawer.thin = at >= 0 && drawer.paints [ at ].pixel.value ? at : -1;

	return drawer.thin;

}

bool graphics::meshes_part_paint ( mesh_drawer& drawer, gpu::commands list, const mesh_item& item, int32_t thin ) {

	return thin >= 0 ? paints_use ( drawer, list, thin, drawer.opaque ) : meshes_paint ( drawer, list, item );

}

bool graphics::meshes_draw_files ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, bool casters_only, int32_t blend ) {

	int32_t slot = -1;

	if ( !casters_only && blend == MESH_BLEND_OPAQUE && drawer.eclipse.moving )
		return bodies_draw ( drawer, list, items, false );

	drawer.repeats.draws.clear ( );

	for ( int32_t i = 0; i < count; i++ )
		if ( meshes_file_here ( drawer, items [ i ], casters_only, blend, slot ) && !repeats_gather ( drawer, items, i, slot, casters_only ) )
			return false;

	return repeats_draw ( drawer, list, items, casters_only ) && ( !casters_only || drawer.eclipse.flakes.way != flake_way::REST || flakes_draw ( drawer, list, items, drawer.eclipse.flakes.shadow, true ) );

}

bool graphics::meshes_lines_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth ) {

	shade::result vertex_code;
	shade::result pixel_code;

	if ( !shaders_compile ( mesh_line_source, "line_vertex", vertex_code, drawer.problem ) || !shaders_compile ( mesh_line_source, "line_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::pipeline_desc desc;

	drawer.line_vertex = shaders_make ( on, vertex_code );
	drawer.line_pixel = shaders_make ( on, pixel_code );

	if ( !shaders_layouts ( on, stages, 2, drawer.line_layouts ) || !drawer.line_vertex.value || !drawer.line_pixel.value ) {

		drawer.problem = stock::text ( "the line shaders or layouts could not be made" );

		return false;

	}

	desc.vertex = drawer.line_vertex;
	desc.pixel = drawer.line_pixel;
	desc.layout_count = 1;
	desc.layouts [ 0 ] = drawer.line_layouts [ 0 ];
	desc.draw_data_size = 64;
	desc.streams [ 0 ].stride = MESH_LINE_BYTES;
	desc.stream_count = 1;
	desc.attributes [ 0 ] = gpu::vertex_attribute { 0, 0, gpu::vertex_format::FLOAT3, 0 };
	desc.attributes [ 1 ] = gpu::vertex_attribute { 1, 0, gpu::vertex_format::FLOAT4, 12 };
	desc.attribute_count = 2;
	desc.shape = gpu::topology::LINES;
	desc.colors [ 0 ] = color;
	desc.blends [ 0 ] = gpu::blend_alpha ( );
	desc.color_count = 1;
	desc.depth = depth;
	desc.depth_test = true;
	desc.depth_write = false;
	desc.depth_compare = gpu::compare::GREATER_EQUAL;
	desc.name = "lines";
	drawer.lines.desc = desc;

	return true;

}

bool graphics::meshes_draw_lines ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const mesh_line* lines, int32_t count ) {

	if ( count <= 0 )
		return true;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( count ) * 2 * MESH_LINE_BYTES, offset );

	if ( !into )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		uint8_t* at = into + static_cast < int64_t > ( i ) * 2 * MESH_LINE_BYTES;

		stock::bytes_copy ( at, lines [ i ].from, 12 );
		stock::bytes_copy ( at + 12, lines [ i ].color, 16 );
		stock::bytes_copy ( at + MESH_LINE_BYTES, lines [ i ].to, 12 );
		stock::bytes_copy ( at + MESH_LINE_BYTES + 12, lines [ i ].color, 16 );

	}

	drawer.draws++;

	return gpu::pipeline_set ( list, sampling_take ( drawer.on, drawer.lines, drawer.samples ) ) && gpu::draw_data ( list, view_projection, 64 ) && gpu::vertices_set ( list, 0, drawer.instances.buffer, offset ) && gpu::draw ( list, count * 2 );

}

gpu::texture graphics::meshes_file_picture ( const mesh_model_slot& file, int32_t index, gpu::texture fallback ) {

	return index >= 0 && index < file.pictures.count ( ) && file.pictures [ index ].value ? file.pictures [ index ] : fallback;

}

void graphics::meshes_point_write ( const models::model_vertex& vertex, float* out ) {

	for ( int32_t a = 0; a < 3; a++ ) {

		out [ a ] = vertex.position [ a ];
		out [ 3 + a ] = vertex.normal [ a ];

	}

	out [ 6 ] = vertex.uv [ 0 ];
	out [ 7 ] = vertex.uv [ 1 ];

	uint16_t tint [ 4 ];

	for ( int32_t a = 0; a < 4; a++ ) {

		out [ 8 + a ] = vertex.tangent [ a ];
		tint [ a ] = stock::half_from_float ( models::model_tint_share ( vertex.tint [ a ] ) );

	}

	stock::bytes_copy ( out + 12, tint, sizeof ( tint ) );

}

void graphics::meshes_file_pose ( const mesh_model_slot& file, const mesh_item& item, stock::list < stock::matrix4 >& deltas ) {

	float time = 0.0f;

	deltas.clear ( );

	if ( !item.pose.empty ( ) && item.pose.count ( ) == file.nodes.count ( ) ) {

		models::model_deltas ( file.nodes, item.pose, deltas );

		return;

	}

	const models::model_clip* clip = meshes_file_clip ( file, item, time );

	if ( clip )
		models::model_pose ( file.nodes, clip, time, deltas );

}

const models::model_clip* graphics::meshes_file_clip ( const mesh_model_slot& file, const mesh_item& item, float& time ) {

	const models::model_clip* clip = nullptr;

	time = 0.0f;

	if ( !item.animated || file.nodes.empty ( ) )
		return nullptr;

	for ( int32_t c = 0; !clip && c < file.clips.count ( ); c++ )
		if ( item.clip.empty ( ) || item.clip == file.clips [ c ].name )
			clip = &file.clips [ c ];

	if ( !clip )
		return nullptr;

	time = item.clip_time;

	if ( item.loop && clip->length > 0.0f )
		time = stock::wrap ( time, 0.0f, clip->length );
	else
		time = stock::clamp ( time, 0.0f, clip->length );

	return clip;

}

void graphics::meshes_file_weights ( const mesh_model_slot& file, const mesh_item& item, stock::list < float >& out ) {

	float time = 0.0f;
	int32_t total = 0;

	const models::model_clip* clip = meshes_file_clip ( file, item, time );

	for ( const models::model_node& one : file.nodes )
		total += one.weights.count ( );

	if ( !item.weights.empty ( ) && item.weights.count ( ) == total )
		out = item.weights;
	else
		models::model_weights ( file.nodes, clip, time, out );

	if ( file.flesh.regions.empty ( ) )
		return;

	stock::list < stock::transform > locals;
	bool posed = item.pose.count ( ) == file.nodes.count ( );

	if ( !posed )
		models::model_locals ( file.nodes, clip, time, locals );

	models::flesh_weights ( file.flesh, file.flesh_joints, file.nodes, posed ? item.pose : locals, out );

}

uint64_t graphics::meshes_pose_key ( const mesh_item& item ) {

	uint64_t key = 14695981039346656037ull;
	uint8_t flags [ 2 ] = { static_cast < uint8_t > ( item.animated ? 1 : 0 ), static_cast < uint8_t > ( item.loop ? 1 : 0 ) };

	key = skinning_hash ( key, flags, 2 );
	key = skinning_hash ( key, item.clip.get ( ), item.clip.size ( ) );
	key = skinning_hash ( key, &item.clip_time, 4 );
	key = skinning_hash ( key, item.pose.data ( ), static_cast < int64_t > ( item.pose.count ( ) ) * static_cast < int64_t > ( sizeof ( stock::transform ) ) );
	key = skinning_hash ( key, item.weights.data ( ), static_cast < int64_t > ( item.weights.count ( ) ) * 4 );

	return key;

}

bool graphics::meshes_part_drawn ( const mesh_item& item, const models::model_part& part ) {

	for ( const stock::name& material : item.materials )
		if ( material == stock::name ( part.material ) )
			return !item.others;

	return item.materials.empty ( ) || item.others;

}

bool graphics::meshes_item_points ( mesh_drawer& drawer, int32_t slot, const mesh_item& item, bool bound, gpu::buffer& buffer, int64_t& offset ) {

	const mesh_model_slot& file = drawer.files [ slot ];

	buffer = bound ? file.skinning.bound : file.points;
	offset = 0;

	stock::list < float > weights;

	if ( !file.skinning.morphs.empty ( ) )
		meshes_file_weights ( file, item, weights );

	if ( !file.skinning.morphs.empty ( ) && skinning_weighted ( file.skinning, weights, file.weight_firsts ) ) {

		uint64_t key = skinning_hash ( meshes_pose_key ( item ), weights.data ( ), static_cast < int64_t > ( weights.count ( ) ) * 4 );

		if ( !skinning_points ( drawer.skinned, slot, key, file.skinning, weights, file.weight_firsts, bound, buffer, offset ) )
			return false;

	}

	shifting_find ( drawer, item, bound, buffer, offset );

	return true;

}

bool graphics::meshes_body_unseen ( const mesh_drawer& drawer, const mesh_model_slot& file, const mesh_item& item, const stock::list < stock::matrix4 >& deltas ) {

	const material_slot* look = materials_find ( drawer, item.material );
	stock::list < stock::matrix4 > joints;
	stock::list < float > weights;
	float middle [ 3 ] = { };
	float radius = 0.0f;

	if ( file.skinning.reaches.empty ( ) || ( look && ( look->shift >= 0 || look->sway + look->flutter > 0.0f ) ) )
		return false;

	if ( !file.skinning.morphs.empty ( ) ) {

		meshes_file_weights ( file, item, weights );

		if ( skinning_weighted ( file.skinning, weights, file.weight_firsts ) )
			return false;

	}

	skinning_joints ( file.skins, file.nodes, deltas, joints );

	return skinning_ball ( file.skinning.reaches, joints, item.model, middle, radius ) && !batches_seen ( drawer.repeats.cut, middle, radius );

}

float graphics::meshes_skinned_allowed ( const mesh_drawer& drawer, const mesh_model_slot& file, const mesh_item& item ) {

	const material_slot* look = materials_find ( drawer, item.material );
	bool blows = look && look->sway + look->flutter > 0.0f && file.high [ 1 ] > file.low [ 1 ];

	return blows || shifting_key ( drawer, item ) != 0 ? 0.0f : details_allowed ( drawer.details, item.model, file.low, file.high );

}

bool graphics::meshes_draw_skinned ( mesh_drawer& drawer, gpu::commands list, const float* constants, int32_t constants_size, gpu::bind_set lamps, const mesh_item* items, int32_t count, bool casters_only, int32_t blend ) {

	int32_t wanted = 0;
	int32_t slot = -1;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( !meshes_file_here ( drawer, items [ i ], casters_only, blend, slot ) || !drawer.files [ slot ].skinning.skinned )
			continue;

		for ( const models::model_part& part : drawer.files [ slot ].parts )
			if ( part.skin >= 0 )
				wanted += 2;

	}

	int32_t sides = blend != MESH_BLEND_OPAQUE && count > 0 ? materials_sides ( drawer, items [ 0 ] ) : 0;
	sampled_pipeline& shown = blend == MESH_BLEND_ALPHA ? ( drawer.mixing_open ? drawer.skinned.mixed [ sides ] : drawer.skinned.glass [ sides ] ) : ( blend == MESH_BLEND_ADD ? drawer.skinned.shine [ sides ] : drawer.skinned.mesh );
	gpu::pipeline pipeline = casters_only ? drawer.skinned.shadow : sampling_take ( drawer.on, shown, drawer.samples, drawer.way );

	if ( wanted == 0 || !pipeline.value )
		return true;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( wanted ) * SKINNING_INSTANCE_BYTES, offset );
	gpu::buffer instances = drawer.instances.buffer;
	int32_t written = 0;
	bool fine = into != nullptr && gpu::pipeline_set ( list, pipeline ) && gpu::draw_data ( list, constants, constants_size ) && ( casters_only || gpu::bind_set_use ( list, 1, lamps ) );
	uint32_t joint_set = 0;

	drawer.painting = -1;

	for ( int32_t i = 0; fine && i < count; i++ ) {

		if ( !meshes_file_here ( drawer, items [ i ], casters_only, blend, slot ) || !drawer.files [ slot ].skinning.skinned )
			continue;

		const mesh_model_slot& file = drawer.files [ slot ];
		stock::list < stock::matrix4 > deltas;
		gpu::buffer points;
		int64_t points_at = 0;

		int32_t shown_as = 0;

		meshes_file_pose ( file, items [ i ], deltas );

		if ( !casters_only && !drawer.eclipse.moving && meshes_body_unseen ( drawer, file, items [ i ], deltas ) ) {

			drawer.repeats.hidden++;

			continue;

		}

		int32_t first = skinning_rows ( drawer.skinned, slot, meshes_pose_key ( items [ i ] ), file.skinning, file.skins, file.nodes, deltas );
		gpu::bind_set joints = skinning_set ( drawer.skinned );

		if ( first < 0 || !joints.value || !meshes_item_points ( drawer, slot, items [ i ], true, points, points_at ) )
			continue;

		int32_t paint = casters_only ? holes_paint ( drawer, items [ i ].material ) : materials_paint ( drawer, items [ i ].material );

		if ( paint != drawer.painting ) {

			fine = casters_only ? holes_use ( drawer, list, items [ i ].material, hole_kind::SKINNED ) : paints_use ( drawer, list, paint, shown );
			joint_set = 0;

		}

		if ( fine && joints.value != joint_set ) {

			fine = gpu::bind_set_use ( list, 3, joints );
			joint_set = joints.value;

		}

		fine = fine && gpu::vertices_set ( list, 0, points, points_at ) && gpu::vertices_set ( list, 1, file.skinning.bones, 0 ) && gpu::vertices_set ( list, 2, instances, offset ) && gpu::indices_set ( list, file.indices, 0, true );

		for ( int32_t p = 0; fine && p < file.parts.count ( ); p++ ) {

			const models::model_part& part = file.parts [ p ];
			mesh_part_look look;

			if ( part.skin < 0 || !meshes_part_drawn ( items [ i ], part ) )
				continue;

			fine = meshes_part_look ( drawer, file, part, items [ i ], casters_only, look );
			mesh_instance placed = meshes_instance ( items [ i ] );

			wind_place ( drawer, items [ i ], file.low [ 1 ], file.high [ 1 ], placed );

			detail_pick picks [ 2 ];
			int32_t picked = details_pick ( part, meshes_skinned_allowed ( drawer, file, items [ i ] ), drawer.details.fade, picks );
			int32_t shaded = look.thin >= 0 ? look.thin : paint;

			if ( !casters_only && shaded != drawer.painting )
				fine = fine && paints_use ( drawer, list, shaded, shown ) && gpu::bind_set_use ( list, 3, joints );

			fine = fine && gpu::bind_set_use ( list, 2, look.set );

			for ( int32_t d = 0; fine && d < picked; d++ ) {

				const float lit [ 2 ] = { meshes_lit ( items [ i ] ), static_cast < float > ( picks [ d ].level * 4 ) + picks [ d ].share };

				skinning_instance ( placed.model, look.color, look.surface, look.glow, items [ i ].own, lit, first, into + static_cast < int64_t > ( written ) * SKINNING_INSTANCE_BYTES );
				fine = bodies_draw_one ( drawer, list, casters_only || blend != MESH_BLEND_OPAQUE ? -1 : i, shown_as++, picks [ d ].index_count, picks [ d ].first_index, 2, instances, offset, SKINNING_INSTANCE_BYTES, written );
				written++;

			}

		}

	}

	return fine;

}

gpu::bind_set graphics::meshes_plain_set ( mesh_drawer& drawer, bool casters_only ) {

	const gpu::texture pictures [ MESH_MATERIAL_PICTURES ] = { drawer.white, drawer.flat, drawer.white, drawer.white, drawer.white };

	return casters_only ? shadows_material ( drawer, drawer.white, drawer.plain_values, drawer.slant_filters [ 0 ] ) : meshes_material_set ( drawer, pictures, drawer.plain_values, drawer.picture_filter );

}

gpu::bind_set graphics::meshes_material_set ( mesh_drawer& drawer, const gpu::texture* pictures, gpu::buffer values, gpu::sampler filter, int32_t paint ) {

	const shade::reflection* seen = paint >= 0 ? &drawer.paints [ paint ].program.made.reflect : nullptr;

	for ( const mesh_material_set& one : drawer.materials ) {

		bool same = one.values == values.value && one.filter == filter.value;

		for ( int32_t p = 0; p < MESH_MATERIAL_PICTURES; p++ )
			same = same && one.pictures [ p ] == pictures [ p ].value;

		if ( same )
			return one.set;

	}

	gpu::bind_item items [ MESH_MATERIAL_PICTURES + 2 ];
	mesh_material_set made;

	for ( int32_t p = 0; p < MESH_MATERIAL_PICTURES; p++ ) {

		items [ p ].slot = seen ? shaders_binding ( *seen, stock::writer ( ).add ( "mesh_" ).add ( layering_picture_names [ p ] ).take ( ).get ( ) ) : drawer.material_bindings [ p ];
		items [ p ].picture = gpu::texture_view ( drawer.on, pictures [ p ] );
		made.pictures [ p ] = pictures [ p ].value;

	}

	items [ MESH_MATERIAL_PICTURES ].slot = seen ? shaders_binding ( *seen, "mesh_picture_filter" ) : drawer.picture_filter_binding;
	items [ MESH_MATERIAL_PICTURES ].filter = filter;
	items [ MESH_MATERIAL_PICTURES + 1 ].slot = seen ? shaders_binding ( *seen, "mesh_material" ) : drawer.values_binding;
	items [ MESH_MATERIAL_PICTURES + 1 ].data = values;
	items [ MESH_MATERIAL_PICTURES + 1 ].size = MATERIALS_BUFFER_BYTES;
	made.values = values.value;
	made.filter = filter.value;
	made.set = gpu::bind_set_make ( drawer.on, seen ? drawer.paints [ paint ].layout : drawer.layouts [ 2 ], items, MESH_MATERIAL_PICTURES + 2 );

	if ( made.set.value )
		drawer.materials.push ( made );

	return made.set;

}

bool graphics::meshes_parts_show ( const stock::list < models::model_part >& parts, int32_t image ) {

	for ( const models::model_part& part : parts )
		if ( part.image == image || part.glow_image == image )
			return true;

	return false;

}

float graphics::meshes_parts_cut ( const stock::list < models::model_part >& parts, int32_t image ) {

	for ( const models::model_part& part : parts )
		if ( part.image == image && part.cutout > 0.0f )
			return part.cutout;

	return 0.0f;

}

gpu::texture graphics::meshes_picture ( mesh_drawer& drawer, gpu::commands list, const models::model_image& image, bool shown, models::material_packing how, stock::text& packing, int32_t fewer, image::picture* ready, float cut ) {

	image::picture read;
	packed_picture packed;
	stock::text key;
	pack_blocks blocks = packs_blocks ( gpu::device_features ( drawer.on ), how );

	packing = stock::text ( );

	if ( image.bytes.empty ( ) )
		return gpu::texture ( );

	if ( drawer.packs && drawer.packs->care != pack_care::PLAIN && how != models::material_packing::PLAIN && blocks != pack_blocks::COUNT )
		key = packs_key ( image.bytes, shown, how, blocks, cut );

	if ( !key.empty ( ) && packs_find ( *drawer.packs, key, packed ) )
		return meshes_picture_packed ( drawer, list, packed, fewer );

	if ( !ready && !packs_open ( image.bytes, shown, read ) )
		return gpu::texture ( );

	gpu::texture made = meshes_picture_plain ( drawer, list, ready ? *ready : read, fewer, cut );

	if ( made.value && !key.empty ( ) && drawer.packs->count > 0 ) {

		packs_ask ( *drawer.packs, key, image.bytes, shown, how, blocks, cut );
		packing = stock::move ( key );
		drawer.packs_seen = -1;

	}

	return made;

}

gpu::texture graphics::meshes_picture_plain ( mesh_drawer& drawer, gpu::commands list, const image::picture& plain, int32_t fewer, float cut ) {

	stock::list < image::picture > levels;
	stock::list < const uint8_t* > from;

	if ( !packs_levels ( plain, levels, cut ) )
		return gpu::texture ( );

	for ( const image::picture& level : levels )
		from.push ( level.pixels );

	return meshes_picture_send ( drawer, list, plain.srgb ? gpu::format::RGBA8_SRGB : gpu::format::RGBA8_UNORM, plain.width, plain.height, from, fewer );

}

gpu::texture graphics::meshes_picture_packed ( mesh_drawer& drawer, gpu::commands list, const packed_picture& packed, int32_t fewer ) {

	const pack_head& head = packed.head;
	image::block_kind kind = static_cast < image::block_kind > ( head.kind );
	const uint8_t* at = packed.bytes.data ( );
	stock::list < const uint8_t* > from;

	for ( int32_t level = 0; level < head.levels; level++ ) {

		from.push ( at );
		at += image::packing_bytes ( kind, gpu::texture_mip_size ( head.width, level ), gpu::texture_mip_size ( head.height, level ) );

	}

	return meshes_picture_send ( drawer, list, gpu::blocks_format ( kind, head.srgb != 0 ), head.width, head.height, from, fewer );

}

gpu::texture graphics::meshes_picture_send ( mesh_drawer& drawer, gpu::commands list, gpu::format pixels, int32_t width, int32_t height, const stock::list < const uint8_t* >& levels, int32_t fewer ) {

	gpu::texture_desc desc;
	ration_ask& told = drawer.rations.sent;

	told.pixels = pixels;
	told.width = width;
	told.height = height;
	told.levels = levels.count ( );
	told.across = drawer.rations.asking;
	told.given = told.across < RATIONS_WHOLE ? rations_first ( told, drawer.rations.blur ) : 0;

	int32_t first = meshes_fewer_levels ( width, height, levels.count ( ), stock::max ( fewer, told.given ) );

	desc.width = gpu::texture_mip_size ( width, first );
	desc.height = gpu::texture_mip_size ( height, first );
	desc.mips = levels.count ( ) - first;
	desc.pixels = pixels;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
	desc.name = "model picture";

	gpu::texture made = gpu::texture_make ( drawer.on, desc );
	bool sent = made.value != 0;

	for ( int32_t level = first; sent && level < levels.count ( ); level++ )
		sent = gpu::upload_to_texture ( list, made, level - first, 0, levels [ level ], 0 );

	if ( sent )
		return made;

	if ( made.value )
		gpu::texture_destroy ( drawer.on, made );

	return gpu::texture ( );

}

void graphics::meshes_picture_drop ( mesh_drawer& drawer, gpu::texture& which ) {

	if ( !which.value )
		return;

	finishes_forget ( drawer, which );
	gpu::texture_destroy ( drawer.on, which );
	which = gpu::texture ( );

}

void graphics::meshes_picture_take ( mesh_drawer& drawer, gpu::commands list, stock::text& packing, gpu::texture& texture, int32_t fewer ) {

	packed_picture packed;

	if ( packing.empty ( ) || packs_step ( *drawer.packs, packing ) < pack_step::DONE )
		return;

	gpu::texture made = packs_find ( *drawer.packs, packing, packed ) ? meshes_picture_packed ( drawer, list, packed, fewer ) : gpu::texture ( );

	packing = stock::text ( );

	if ( !made.value )
		return;

	meshes_picture_drop ( drawer, texture );
	texture = made;

}

void graphics::meshes_packs_take ( mesh_drawer& drawer, gpu::commands list ) {

	if ( !drawer.packs || drawer.packs->finished.load ( ) == drawer.packs_seen )
		return;

	drawer.packs_seen = drawer.packs->finished.load ( );

	for ( mesh_picture_slot& one : drawer.picture_files )
		meshes_picture_take ( drawer, list, one.packing, one.texture, one.fewer );

	for ( mesh_model_slot& one : drawer.files )
		for ( int32_t p = 0; p < one.packing.count ( ); p++ )
			meshes_picture_take ( drawer, list, one.packing [ p ], one.pictures [ p ], drawer.fewer [ 0 ] );

}
void graphics::meshes_lamp_sets_drop ( mesh_drawer& drawer ) {

	for ( const mesh_lamp_set& one : drawer.lamp_sets )
		gpu::bind_set_destroy ( drawer.on, one.set );

	drawer.lamp_sets.clear ( );

}

void graphics::meshes_pass_items ( mesh_drawer& drawer, int64_t offset, gpu::texture behind, gpu::bind_item* items ) {

	items [ 0 ].slot = drawer.lamp_binding;
	items [ 0 ].data = drawer.lamp_memory.buffer;
	items [ 0 ].offset = offset;
	items [ 0 ].size = drawer.lamp_size;
	items [ 1 ].slot = drawer.shadow_binding;
	items [ 1 ].picture = gpu::texture_view ( drawer.on, drawer.shadow_color );
	items [ 2 ].slot = drawer.shadow_filter_binding;
	items [ 2 ].filter = drawer.shadow_filter;
	items [ 3 ].slot = drawer.lamp_shadow_binding;
	items [ 3 ].picture = gpu::texture_view ( drawer.on, drawer.shelf.color.value ? drawer.shelf.color : drawer.white );
	items [ 4 ].slot = drawer.sky_binding;
	items [ 4 ].picture = gpu::texture_view ( drawer.on, skies_texture ( drawer ) );
	items [ 5 ].slot = drawer.sky_filter_binding;
	items [ 5 ].filter = drawer.sky_filter;
	items [ 6 ].slot = drawer.sky_rough_binding;
	items [ 6 ].picture = gpu::texture_view ( drawer.on, drawer.overcasts ? drawer.overcast.rough : drawer.airy ? drawer.air.rough : drawer.sky_rough.value ? drawer.sky_rough : drawer.white );
	items [ 7 ].slot = drawer.response_binding;
	items [ 7 ].picture = gpu::texture_view ( drawer.on, drawer.response );
	items [ 8 ].slot = drawer.behind_binding;
	items [ 8 ].picture = gpu::texture_view ( drawer.on, behind.value ? behind : drawer.white );
	items [ 9 ].slot = drawer.lampshade_binding;
	items [ 9 ].picture = gpu::texture_view ( drawer.on, drawer.lampshade_pictures );
	items [ 10 ].slot = drawer.lampshade_filter_binding;
	items [ 10 ].filter = drawer.picture_filter;
	items [ 11 ].slot = drawer.deep_binding;
	items [ 11 ].picture = gpu::texture_view ( drawer.on, drawer.nearby ? drawer.nearby->deep : drawer.white );
	items [ 12 ].slot = drawer.open_binding;
	items [ 12 ].picture = gpu::texture_view ( drawer.on, drawer.nearby ? drawer.nearby->open : drawer.white );
	items [ 13 ].slot = drawer.before_binding;
	items [ 13 ].picture = gpu::texture_view ( drawer.on, drawer.mirror.before ? drawer.mirror.before->light.picture : drawer.white );
	items [ 14 ].slot = drawer.facing_binding;
	items [ 14 ].picture = gpu::texture_view ( drawer.on, drawer.nearby ? drawer.nearby->facing : drawer.white );
	items [ 15 ].slot = drawer.surrounds_binding;
	items [ 15 ].picture = gpu::texture_view ( drawer.on, drawer.surrounds.pictures.value ? drawer.surrounds.pictures : drawer.no_surrounds );
	items [ 16 ].slot = drawer.spread_binding;
	items [ 16 ].picture = gpu::texture_view ( drawer.on, drawer.spread.value ? drawer.spread : drawer.white );
	items [ 17 ].slot = drawer.cloud_binding;
	items [ 17 ].picture = gpu::texture_view ( drawer.on, drawer.cloud_shade.value ? drawer.cloud_shade : drawer.white );
	items [ 18 ].slot = drawer.traced_binding;
	items [ 18 ].picture = gpu::texture_view ( drawer.on, drawer.traced.value ? drawer.traced : drawer.white );
	items [ 19 ].slot = drawer.spilled_binding;
	items [ 19 ].picture = gpu::texture_view ( drawer.on, drawer.spilled.value ? drawer.spilled : drawer.white );
	items [ 20 ].slot = drawer.sunned_binding;
	items [ 20 ].picture = gpu::texture_view ( drawer.on, drawer.sunned.value ? drawer.sunned : drawer.white );
	items [ 21 ].slot = drawer.lamped_binding;
	items [ 21 ].picture = gpu::texture_view ( drawer.on, drawer.lamped.value ? drawer.lamped : drawer.white );
	items [ 22 ].slot = drawer.baked.points_binding;
	items [ 22 ].data = drawer.baked.points;
	items [ 23 ].slot = drawer.baked.picture_binding;
	items [ 23 ].picture = gpu::texture_view ( drawer.on, drawer.baked.picture.value ? drawer.baked.picture : drawer.no_surrounds );
	items [ 24 ].slot = drawer.silvers_binding;
	items [ 24 ].picture = gpu::texture_view ( drawer.on, drawer.silvers && !drawer.silvers->looks.empty ( ) ? drawer.silvers->picture : drawer.no_surrounds );
	items [ 25 ].slot = drawer.sky_even_binding;
	items [ 25 ].picture = gpu::texture_view ( drawer.on, drawer.overcasts ? drawer.overcast.even : drawer.white );
	items [ 26 ].slot = drawer.crowded_binding;
	items [ 26 ].picture = gpu::texture_view ( drawer.on, drawer.crowded.value ? drawer.crowded : drawer.white );

}

gpu::bind_set graphics::meshes_lamp_set ( mesh_drawer& drawer, int64_t offset, gpu::texture behind ) {

	uint32_t buffer = drawer.lamp_memory.buffer.value;
	gpu::texture sky = skies_texture ( drawer );
	gpu::texture beneath = skies_beneath ( drawer );
	gpu::texture deep = drawer.nearby ? drawer.nearby->deep : drawer.white;
	gpu::texture before = drawer.mirror.before ? drawer.mirror.before->light.picture : drawer.white;
	uint32_t silvers = drawer.silvers && !drawer.silvers->looks.empty ( ) ? drawer.silvers->picture.value : 0;

	for ( const mesh_lamp_set& one : drawer.lamp_sets )
		if ( one.buffer == buffer && one.offset == offset && one.size == drawer.lamp_size && one.sky == sky.value && one.behind == behind.value && one.deep == deep.value && one.before == before.value && one.spread == drawer.spread.value && one.cloud == drawer.cloud_shade.value && one.traced == drawer.traced.value && one.spilled == drawer.spilled.value && one.sunned == drawer.sunned.value && one.lamped == drawer.lamped.value && one.crowded == drawer.crowded.value && one.baked == drawer.baked.points.value && one.silvers == silvers )
			return one.set;

	bool stale = false;

	for ( const mesh_lamp_set& one : drawer.lamp_sets )
		stale = stale || ( one.buffer != buffer && one.buffer != drawer.lamp_memory.resting.value ) || ( one.sky != beneath.value && one.sky != drawer.overcast.panorama.value );

	if ( stale || drawer.lamp_sets.count ( ) >= MESH_LAMP_SETS_MOST )
		meshes_lamp_sets_drop ( drawer );

	gpu::bind_item items [ MESH_PASS_ITEMS ];
	mesh_lamp_set made;

	meshes_pass_items ( drawer, offset, behind, items );
	made.buffer = buffer;
	made.offset = offset;
	made.size = drawer.lamp_size;
	made.sky = sky.value;
	made.behind = behind.value;
	made.deep = deep.value;
	made.before = before.value;
	made.spread = drawer.spread.value;
	made.cloud = drawer.cloud_shade.value;
	made.traced = drawer.traced.value;
	made.spilled = drawer.spilled.value;
	made.sunned = drawer.sunned.value;
	made.lamped = drawer.lamped.value;
	made.crowded = drawer.crowded.value;
	made.baked = drawer.baked.points.value;
	made.silvers = silvers;
	made.set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 1 ], items, MESH_PASS_ITEMS );

	if ( made.set.value )
		drawer.lamp_sets.push ( made );

	return made.set;

}

float graphics::meshes_layers ( uint32_t mask ) {

	return static_cast < float > ( mask & MESH_LAYERS_ALL );

}

float graphics::meshes_lit ( const mesh_item& item ) {

	return meshes_layers ( item.layers ) + ( item.material.empty ( ) && item.blend == MESH_BLEND_ADD ? MESH_ITEM_ADDS : 0.0f ) + static_cast < float > ( item.mark ) * MESH_ITEM_MARK;

}

float graphics::meshes_lamp_tiles ( const mesh_lamp& lamp ) {

	return lamp.shadow_first >= 0 ? static_cast < float > ( lamp.shadow_tiles ) : 0.0f;

}

void graphics::meshes_lamp_write ( const mesh_lamp& lamp, float* out ) {

	for ( int32_t i = 0; i < 3; i++ ) {

		out [ i ] = lamp.position [ i ];
		out [ 4 + i ] = lamp.color [ i ];
		out [ 8 + i ] = lamp.toward [ i ];
		out [ 16 + i ] = lamp.across [ i ];

	}

	out [ 3 ] = lamp.range > 0.0f ? lamp.range : 0.0001f;
	out [ 7 ] = static_cast < float > ( lamp.kind );
	out [ 11 ] = lamp.outer;
	out [ 12 ] = lamp.kind == MESH_LAMP_PANEL ? lamp.half_high : stock::max ( lamp.inner, lamp.outer + 0.0001f );
	out [ 14 ] = meshes_lamp_tiles ( lamp );
	out [ 15 ] = meshes_layers ( lamp.layers ) + ( lamp.real ? MESH_LAMP_REAL : 0.0f );
	out [ 19 ] = lamp.kind == MESH_LAMP_PANEL ? lamp.half_wide : 0.0f;
	out [ 20 ] = lamp.contact;
	out [ 22 ] = static_cast < float > ( lamp.form );
	out [ 23 ] = lamp.kind != MESH_LAMP_PANEL ? lamp.wide : lamp.form == MESH_LAMP_BALL ? lamp.half_wide : stock::max ( lamp.half_wide, lamp.half_high );

}

void graphics::meshes_source ( stock::writer& into, const char* met ) {

	into.add ( wind_values_source ).add ( palettes_single_source );
	meshes_source_shared ( into, met );

}

void graphics::meshes_source_shared ( stock::writer& into, const char* met ) {

	into.add ( wind_source ).add ( details_source ).add ( panels_shader_source ).add ( paints_surface_source ).add ( paints_plain_source ).add ( layering_plain_source ).add ( lobes_plain_source ).add ( softness_source ).add ( mirrors_source ).add ( fogs_share_source ).add ( fogs_source ).add ( reveals_source ).add ( facings_source ).add ( mixing_source ).add ( mesh_shader_source ).add ( met ).add ( liquids_plain_source );

}

bool graphics::meshes_program_begin ( mesh_drawer& drawer ) {

	shade::result vertex_code;
	shade::result pixel_code;
	stock::writer source;

	meshes_source ( source );

	if ( !shaders_compile ( source.get ( ), "mesh_vertex", vertex_code, drawer.problem ) || !shaders_compile ( source.get ( ), "mesh_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };

	drawer.vertex = shaders_make ( drawer.on, vertex_code );
	drawer.pixel = shaders_make ( drawer.on, pixel_code );

	if ( !shaders_layouts ( drawer.on, stages, 2, drawer.layouts ) || !drawer.vertex.value || !drawer.pixel.value ) {

		drawer.problem = stock::text ( "the mesh shaders or layouts could not be made" );

		return false;

	}

	drawer.lamp_binding = shaders_binding ( pixel_code.reflect, "mesh_lamps" );
	drawer.shadow_binding = shaders_binding ( pixel_code.reflect, "mesh_shadow" );
	drawer.shadow_filter_binding = shaders_binding ( pixel_code.reflect, "mesh_shadow_filter" );
	drawer.lamp_shadow_binding = shaders_binding ( pixel_code.reflect, "mesh_lamp_shadow" );
	drawer.sky_binding = shaders_binding ( pixel_code.reflect, "mesh_sky" );
	drawer.sky_rough_binding = shaders_binding ( pixel_code.reflect, "mesh_sky_rough" );
	drawer.response_binding = shaders_binding ( pixel_code.reflect, "mesh_response" );
	drawer.behind_binding = shaders_binding ( pixel_code.reflect, "mesh_behind" );
	drawer.sky_filter_binding = shaders_binding ( pixel_code.reflect, "mesh_sky_filter" );
	drawer.surrounds_binding = shaders_binding ( pixel_code.reflect, "mesh_surrounds" );
	drawer.lampshade_binding = shaders_binding ( pixel_code.reflect, "mesh_lampshades" );
	drawer.lampshade_filter_binding = shaders_binding ( pixel_code.reflect, "mesh_lampshade_filter" );
	drawer.deep_binding = shaders_binding ( pixel_code.reflect, "mesh_deep" );
	drawer.open_binding = shaders_binding ( pixel_code.reflect, "mesh_open" );
	drawer.before_binding = shaders_binding ( pixel_code.reflect, "mesh_before" );
	drawer.facing_binding = shaders_binding ( pixel_code.reflect, "mesh_facing" );
	drawer.spread_binding = shaders_binding ( pixel_code.reflect, "mesh_spread" );
	drawer.cloud_binding = shaders_binding ( pixel_code.reflect, "mesh_cloud_shade" );
	drawer.traced_binding = shaders_binding ( pixel_code.reflect, "mesh_traced" );
	drawer.spilled_binding = shaders_binding ( pixel_code.reflect, "mesh_spilled" );
	drawer.sunned_binding = shaders_binding ( pixel_code.reflect, "mesh_sunned" );
	drawer.lamped_binding = shaders_binding ( pixel_code.reflect, "mesh_lamped" );
	drawer.crowded_binding = shaders_binding ( pixel_code.reflect, "mesh_crowded" );
	drawer.baked.points_binding = shaders_binding ( vertex_code.reflect, "mesh_baked_corners" );
	drawer.baked.picture_binding = shaders_binding ( pixel_code.reflect, "mesh_baked" );
	drawer.silvers_binding = shaders_binding ( pixel_code.reflect, "mesh_silvers" );
	drawer.sky_even_binding = shaders_binding ( pixel_code.reflect, "mesh_sky_even" );
	drawer.material_bindings [ 0 ] = shaders_binding ( pixel_code.reflect, "mesh_picture" );
	drawer.material_bindings [ 1 ] = shaders_binding ( pixel_code.reflect, "mesh_bumps" );
	drawer.material_bindings [ 2 ] = shaders_binding ( pixel_code.reflect, "mesh_finish" );
	drawer.material_bindings [ 3 ] = shaders_binding ( pixel_code.reflect, "mesh_glow" );
	drawer.material_bindings [ 4 ] = shaders_binding ( pixel_code.reflect, "mesh_shade" );
	drawer.picture_filter_binding = shaders_binding ( pixel_code.reflect, "mesh_picture_filter" );
	drawer.values_binding = shaders_binding ( pixel_code.reflect, "mesh_material" );

	return true;

}

void graphics::meshes_looks_begin ( mesh_drawer& drawer, gpu::format color, gpu::format depth ) {

	gpu::pipeline_desc desc;

	desc.vertex = drawer.vertex;
	desc.pixel = drawer.pixel;
	desc.layout_count = 3;
	desc.layouts [ 0 ] = drawer.layouts [ 0 ];
	desc.layouts [ 1 ] = drawer.layouts [ 1 ];
	desc.layouts [ 2 ] = drawer.layouts [ 2 ];
	desc.draw_data_size = MESH_DRAW_DATA;
	desc.streams [ 0 ].stride = SOLIDS_POINT_BYTES;
	desc.streams [ 1 ].stride = MESH_INSTANCE_BYTES;
	desc.streams [ 1 ].per_instance = true;
	desc.stream_count = 2;
	desc.attributes [ 0 ] = gpu::vertex_attribute { 0, 0, gpu::vertex_format::FLOAT3, 0 };
	desc.attributes [ 1 ] = gpu::vertex_attribute { 1, 0, gpu::vertex_format::FLOAT3, 12 };
	desc.attributes [ 2 ] = gpu::vertex_attribute { 2, 0, gpu::vertex_format::FLOAT2, 24 };
	desc.attributes [ 3 ] = gpu::vertex_attribute { 3, 0, gpu::vertex_format::FLOAT4, 32 };

	for ( int32_t i = 0; i < 11; i++ )
		desc.attributes [ 4 + i ] = gpu::vertex_attribute { 4 + i, 1, gpu::vertex_format::FLOAT4, i * 16 };

	desc.attributes [ 15 ] = gpu::vertex_attribute { 15, 0, gpu::vertex_format::HALF4, SOLIDS_POINT_TINT };
	desc.attribute_count = 16;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = color;
	desc.color_count = 1;
	desc.depth = depth;
	desc.depth_test = true;
	desc.depth_write = true;
	desc.depth_compare = gpu::compare::GREATER_EQUAL;
	desc.name = "meshes";
	drawer.opaque.desc = desc;
	desc.depth_write = false;

	for ( int32_t i = 0; i < 2; i++ ) {

		desc.culling = i == 0 ? gpu::cull::BACK : gpu::cull::NONE;
		desc.blends [ 0 ] = gpu::blend_alpha ( );
		desc.name = "glass";
		drawer.glass [ i ].desc = desc;
		desc.blends [ 0 ] = gpu::blend_shine ( );
		desc.name = "shine";
		drawer.shine [ i ].desc = desc;
		drawer.mixed [ i ].desc = desc;
		mixing_desc ( drawer.mixed [ i ].desc );

	}

}

void graphics::meshes_slant ( mesh_drawer& drawer, int32_t most ) {

	int32_t at = 0;

	while ( at + 1 < MESH_SLANTS && ( 2 << at ) <= most && drawer.slant_filters [ at + 1 ].value )
		at++;

	drawer.slant = at;
	drawer.picture_filter = drawer.slant_filters [ at ];
	drawer.picture_clamp = drawer.slant_clamps [ at ];

}

gpu::sampler graphics::meshes_filter ( const mesh_drawer& drawer, stock::name picture, bool clamps, bool casters_only ) {

	int32_t slant = casters_only ? 0 : drawer.slant;
	bool whole = false;

	for ( int32_t i = 0; !picture.empty ( ) && i < drawer.picture_files.count ( ); i++ )
		whole = whole || ( drawer.picture_files [ i ].path == picture && drawer.picture_files [ i ].whole );

	if ( whole )
		return clamps ? drawer.whole_clamps [ slant ] : drawer.whole_filters [ slant ];

	return clamps ? drawer.slant_clamps [ slant ] : drawer.slant_filters [ slant ];

}

void graphics::meshes_fewer ( mesh_drawer& drawer, const int32_t* fewer ) {

	stock::list < stock::text > again;
	bool world = drawer.fewer [ 0 ] != fewer [ 0 ];

	for ( int32_t g = 0; g < MESH_PICTURE_GROUPS; g++ )
		drawer.fewer [ g ] = fewer [ g ];

	for ( const mesh_model_slot& one : drawer.files )
		if ( world && one.uploaded && !one.pictures.empty ( ) )
			again.push ( meshes_path ( drawer, stock::text ( one.path.get ( ) ) ) );

	for ( const stock::text& path : again )
		meshes_reload ( drawer, path );

}

int32_t graphics::meshes_fewer_levels ( int32_t width, int32_t height, int32_t levels, int32_t fewer ) {

	int32_t first = 0;

	while ( first < fewer && first + 1 < levels && stock::max ( gpu::texture_mip_size ( width, first + 1 ), gpu::texture_mip_size ( height, first + 1 ) ) >= MESH_FEWER_SIDE )
		first++;

	return first;

}

bool graphics::meshes_pictures_begin ( mesh_drawer& drawer ) {

	gpu::texture_desc blank;
	gpu::sampler_desc smooth;

	blank.width = 1;
	blank.height = 1;
	blank.pixels = gpu::format::RGBA8_UNORM;
	blank.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
	blank.name = "mesh white";
	smooth.name = "mesh pictures";
	drawer.white = gpu::texture_make ( drawer.on, blank );
	blank.kind = gpu::texture_kind::FLAT_ARRAY;
	blank.name = "no lampshades";
	drawer.lampshade_pictures = gpu::texture_make ( drawer.on, blank );
	blank.name = "no surrounds";
	drawer.no_surrounds = gpu::texture_make ( drawer.on, blank );
	blank.kind = gpu::texture_kind::FLAT;
	blank.name = "mesh flat";
	drawer.flat = gpu::texture_make ( drawer.on, blank );
	blank.width = MESH_DOT_SIDE;
	blank.height = MESH_DOT_SIDE;
	blank.name = "mesh dot";
	drawer.dot = gpu::texture_make ( drawer.on, blank );
	blank.width = REFLECTIONS_ACROSS;
	blank.height = REFLECTIONS_ROWS + PANELS_ROWS + LOBES_ROWS;
	blank.pixels = gpu::format::RGBA16_FLOAT;
	blank.name = "reflection strengths";
	drawer.response = gpu::texture_make ( drawer.on, blank );
	bool filters = true;
	int32_t levels = gpu::device_features ( drawer.on ).anisotropy ? MESH_SLANTS : 1;
	bool sharp = gpu::device_adapter ( drawer.on ).kind != gpu::adapter_kind::PROCESSOR;

	for ( int32_t s = 0; s < levels; s++ ) {

		smooth.anisotropy = static_cast < float > ( 1 << s );
		smooth.u = gpu::address::REPEAT;
		smooth.v = gpu::address::REPEAT;
		drawer.slant_filters [ s ] = gpu::sampler_make ( drawer.on, smooth );
		smooth.u = gpu::address::CLAMP;
		smooth.v = gpu::address::CLAMP;
		drawer.slant_clamps [ s ] = gpu::sampler_make ( drawer.on, smooth );
		smooth.larger = gpu::filter::NEAREST;
		smooth.anisotropy = sharp ? smooth.anisotropy : 1.0f;
		drawer.whole_clamps [ s ] = gpu::sampler_make ( drawer.on, smooth );
		smooth.u = gpu::address::REPEAT;
		smooth.v = gpu::address::REPEAT;
		drawer.whole_filters [ s ] = gpu::sampler_make ( drawer.on, smooth );
		smooth.larger = gpu::filter::LINEAR;
		filters = filters && drawer.slant_filters [ s ].value && drawer.slant_clamps [ s ].value && drawer.whole_filters [ s ].value && drawer.whole_clamps [ s ].value;

	}

	drawer.picture_filter = drawer.slant_filters [ 0 ];
	drawer.picture_clamp = drawer.slant_clamps [ 0 ];

	if ( !filters || !drawer.white.value || !drawer.lampshade_pictures.value || !drawer.no_surrounds.value || !drawer.flat.value || !drawer.dot.value || !drawer.response.value ) {

		drawer.problem = stock::text ( "the mesh white picture or filter could not be made" );

		return false;

	}

	return true;

}

bool graphics::meshes_solids_begin ( mesh_drawer& drawer ) {

	solids_build ( drawer.solids );

	gpu::buffer_desc points;
	gpu::buffer_desc indices;

	points.size = static_cast < int64_t > ( drawer.solids.points.count ( ) ) * SOLIDS_POINT_BYTES;
	points.uses = GPU_BUFFER_VERTEX | GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET | GPU_BUFFER_COPY_SOURCE;
	points.name = "solid points";
	indices.size = static_cast < int64_t > ( drawer.solids.indices.count ( ) ) * 4;
	indices.uses = GPU_BUFFER_INDEX | GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET | GPU_BUFFER_COPY_SOURCE;
	indices.name = "solid indices";
	drawer.points = gpu::buffer_make ( drawer.on, points );
	drawer.indices = gpu::buffer_make ( drawer.on, indices );
	indices.uses = GPU_BUFFER_COPY_TARGET | GPU_BUFFER_COPY_SOURCE;
	indices.name = "corners of each solid";
	drawer.solid_corners = gpu::buffer_make ( drawer.on, indices );

	if ( !drawer.points.value || !drawer.indices.value || !drawer.solid_corners.value ) {

		drawer.problem = stock::text ( "the solid buffers could not be made" );

		return false;

	}

	return true;

}

bool graphics::meshes_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth, int32_t samples ) {

	stock::list < mesh_picture_slot > waiting = stock::move ( drawer.picture_files );
	cull_rules rules = drawer.rules;

	for ( int32_t i = waiting.count ( ) - 1; i >= 0; i-- )
		if ( waiting [ i ].texture.value )
			waiting.remove ( i );

	drawer = mesh_drawer ( );
	drawer.picture_files = stock::move ( waiting );
	drawer.rules = rules;
	drawer.on = on;
	drawer.reliefs.color = color;
	drawer.reliefs.depth = depth;
	drawer.instances.name = "mesh instances";
	drawer.lamp_memory.name = "mesh lamps";
	drawer.lamp_memory.uses = GPU_BUFFER_STORAGE;
	drawer.lamp_memory.alignment = stock::max < int64_t > ( gpu::device_limits ( on ).storage_offset_alignment, 16 );

	if ( !meshes_program_begin ( drawer ) )
		return false;

	meshes_looks_begin ( drawer, color, depth );

	if ( !skinning_begin ( drawer.skinned, on, drawer.pixel, drawer.layouts, color, depth ) ) {

		drawer.problem = drawer.skinned.problem;

		return false;

	}

	if ( !standing_begin ( drawer.standing, on, drawer.pixel, drawer.layouts, color, depth ) ) {

		drawer.problem = drawer.standing.problem;

		return false;

	}

	return showing_begin ( drawer ) && palettes_begin ( drawer, color, depth ) && meshes_pictures_begin ( drawer ) && meshes_solids_begin ( drawer ) && finishes_begin ( drawer, gpu::format::RGBA8_SRGB ) && shadows_begin ( drawer, on ) && meshes_lines_begin ( drawer, on, color, depth ) && skies_begin ( drawer, on, color, depth ) && fogs_begin ( drawer, on, color, depth ) && meshes_samples ( drawer, samples );

}

bool graphics::meshes_samples ( mesh_drawer& drawer, int32_t samples ) {

	sampled_pipeline* all [ 15 ] = { &drawer.opaque, &drawer.glass [ 0 ], &drawer.glass [ 1 ], &drawer.shine [ 0 ], &drawer.shine [ 1 ], &drawer.lines, &drawer.sky_pipeline, &drawer.fog_pipeline, &drawer.skinned.mesh, &drawer.skinned.glass [ 0 ], &drawer.skinned.glass [ 1 ], &drawer.skinned.shine [ 0 ], &drawer.skinned.shine [ 1 ], &drawer.standing.mesh, drawer.palettes.ready ? &drawer.palettes.mesh : nullptr };

	if ( drawer.samples == samples )
		return true;

	for ( sampled_pipeline* one : all ) {

		if ( !one || sampling_take ( drawer.on, *one, samples ).value )
			continue;

		drawer.problem = stock::writer ( ).add ( "the pipeline for " ).add ( one->desc.name ).add ( " could not be made with " ).number ( samples ).add ( " samples" ).take ( );

		return false;

	}

	drawer.samples = samples;

	return true;

}

void graphics::meshes_end ( mesh_drawer& drawer ) {

	switching_end ( drawer );
	showing_end ( drawer );
	palettes_end ( drawer );
	eclipses_end ( drawer );
	standing_end ( drawer.standing );
	priming_end ( drawer );
	liquids_end ( drawer );
	decals_end ( drawer );
	paints_end ( drawer );
	living_end ( drawer );
	herding_end ( drawer );
	shifting_end ( drawer );
	sampling_drop ( drawer.on, drawer.opaque );

	for ( int32_t i = 0; i < 2; i++ ) {

		sampling_drop ( drawer.on, drawer.glass [ i ] );
		sampling_drop ( drawer.on, drawer.shine [ i ] );
		sampling_drop ( drawer.on, drawer.mixed [ i ] );

	}

	sampling_drop ( drawer.on, drawer.lines );
	gpu::pipeline_destroy ( drawer.on, drawer.shadow_pipeline );
	sampling_drop ( drawer.on, drawer.sky_pipeline );
	fogs_end ( drawer );
	gpu::shader_destroy ( drawer.on, drawer.sky_vertex );
	gpu::shader_destroy ( drawer.on, drawer.sky_pixel );
	gpu::bind_set_destroy ( drawer.on, drawer.panorama_set );
	gpu::texture_destroy ( drawer.on, drawer.sky_picture );
	gpu::texture_destroy ( drawer.on, drawer.sky_rough );

	if ( gpu::device_valid ( drawer.overcast.on ) )
		overcast_end ( drawer.overcast );

	air_end ( drawer.air );
	surrounds_end ( drawer.surrounds );
	gpu::texture_destroy ( drawer.on, drawer.no_surrounds );
	nights_end ( drawer.nights );
	ribbons_end ( drawer );
	stowing_end ( drawer );
	gpu::texture_destroy ( drawer.on, drawer.response );
	gpu::sampler_destroy ( drawer.on, drawer.sky_filter );

	for ( const mesh_shadow_set& one : drawer.shadow_sets )
		gpu::bind_set_destroy ( drawer.on, one.set );

	for ( const mesh_picture_slot& one : drawer.picture_files )
		gpu::texture_destroy ( drawer.on, one.texture );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.pixel );
	gpu::shader_destroy ( drawer.on, drawer.line_vertex );
	gpu::shader_destroy ( drawer.on, drawer.line_pixel );
	gpu::shader_destroy ( drawer.on, drawer.shadow_vertex );
	gpu::shader_destroy ( drawer.on, drawer.shadow_pixel );

	for ( int32_t i = 0; i < 4; i++ ) {

		gpu::bind_layout_destroy ( drawer.on, drawer.layouts [ i ] );
		gpu::bind_layout_destroy ( drawer.on, drawer.line_layouts [ i ] );
		gpu::bind_layout_destroy ( drawer.on, drawer.shadow_layouts [ i ] );
		gpu::bind_layout_destroy ( drawer.on, drawer.sky_layouts [ i ] );

	}

	for ( const mesh_lamp_set& one : drawer.lamp_sets )
		gpu::bind_set_destroy ( drawer.on, one.set );

	gpu::texture_destroy ( drawer.on, drawer.shadow_color );
	gpu::texture_destroy ( drawer.on, drawer.shadow_depth );
	shelves_drop ( drawer );
	stays_end ( drawer );
	gpu::sampler_destroy ( drawer.on, drawer.shadow_filter );

	for ( mesh_model_slot& one : drawer.files ) {

		gpu::buffer_destroy ( drawer.on, one.points );
		gpu::buffer_destroy ( drawer.on, one.indices );
		skinning_file_drop ( drawer.skinned, one.skinning );

		for ( gpu::texture picture : one.pictures )
			gpu::texture_destroy ( drawer.on, picture );

	}

	skinning_end ( drawer.skinned );
	reliefs_end ( drawer );
	slides_end ( drawer );
	lampshades_end ( drawer );
	materials_end ( drawer );

	for ( const mesh_material_set& one : drawer.materials )
		gpu::bind_set_destroy ( drawer.on, one.set );

	gpu::texture_destroy ( drawer.on, drawer.white );
	gpu::texture_destroy ( drawer.on, drawer.flat );
	gpu::texture_destroy ( drawer.on, drawer.dot );

	for ( int32_t s = 0; s < MESH_SLANTS; s++ ) {

		gpu::sampler_destroy ( drawer.on, drawer.slant_filters [ s ] );
		gpu::sampler_destroy ( drawer.on, drawer.slant_clamps [ s ] );
		gpu::sampler_destroy ( drawer.on, drawer.whole_filters [ s ] );
		gpu::sampler_destroy ( drawer.on, drawer.whole_clamps [ s ] );

	}

	gpu::buffer_destroy ( drawer.on, drawer.points );
	gpu::buffer_destroy ( drawer.on, drawer.indices );
	gpu::buffer_destroy ( drawer.on, drawer.solid_corners );
	instances_drop ( drawer.on, drawer.instances );
	sheets_end ( drawer );
	instances_drop ( drawer.on, drawer.lamp_memory );
	drawer = mesh_drawer ( );

}

bool graphics::meshes_fill ( mesh_drawer& drawer, gpu::commands list ) {

	if ( !drawer.white_filled ) {

		const uint8_t white [ 4 ] = { 255, 255, 255, 255 };
		const uint8_t flat [ 4 ] = { 128, 128, 255, 255 };
		uint8_t dot [ MESH_DOT_SIDE * MESH_DOT_SIDE * 4 ] = { };

		for ( int32_t y = 0; y < MESH_DOT_SIDE; y++ ) {

			for ( int32_t x = 0; x < MESH_DOT_SIDE; x++ ) {

				float dx = ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( MESH_DOT_SIDE ) * 2.0f - 1.0f;
				float dy = ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( MESH_DOT_SIDE ) * 2.0f - 1.0f;
				float fade = stock::clamp ( 1.0f - stock::sqrt ( dx * dx + dy * dy ), 0.0f, 1.0f );
				uint8_t* at = dot + ( y * MESH_DOT_SIDE + x ) * 4;

				at [ 0 ] = 255;
				at [ 1 ] = 255;
				at [ 2 ] = 255;
				at [ 3 ] = static_cast < uint8_t > ( fade * fade * 255.0f + 0.5f );

			}

		}

		stock::list < uint16_t > response;

		reflections_table ( response );
		panels_table ( response );
		lobes_table ( response );
		drawer.white_filled = gpu::upload_to_texture ( list, drawer.white, 0, 0, white, 4 ) && gpu::upload_to_texture ( list, drawer.lampshade_pictures, 0, 0, white, 4 ) && gpu::upload_to_texture ( list, drawer.no_surrounds, 0, 0, white, 4 ) && gpu::upload_to_texture ( list, drawer.flat, 0, 0, flat, 4 ) && gpu::upload_to_texture ( list, drawer.dot, 0, 0, dot, MESH_DOT_SIDE * 4 ) && gpu::upload_to_texture ( list, drawer.response, 0, 0, response.data ( ), REFLECTIONS_ACROSS * 8 );

		if ( !drawer.white_filled )
			return false;

	}

	if ( drawer.filled )
		return true;

	const material_buffer plain;
	material_buffer thin;

	for ( int32_t i = 0; i < 3; i++ )
		thin.look.through [ i ] = MODEL_THIN_THROUGH;

	material_buffer cards = thin;

	cards.look.through [ 3 ] = -MESH_CARD_WHOLE;

	bool fine = gpu::upload_to_buffer ( list, drawer.points, 0, drawer.solids.points.data ( ), static_cast < int64_t > ( drawer.solids.points.count ( ) ) * SOLIDS_POINT_BYTES ) && gpu::upload_to_buffer ( list, drawer.indices, 0, drawer.solids.indices.data ( ), static_cast < int64_t > ( drawer.solids.indices.count ( ) ) * 4 ) && gpu::upload_to_buffer ( list, drawer.solid_corners, 0, drawer.solids.corners.data ( ), static_cast < int64_t > ( drawer.solids.corners.count ( ) ) * 4 ) && materials_send ( drawer, list, &plain, MATERIALS_BUFFER_BYTES, drawer.plain_values ) && materials_send ( drawer, list, &thin, MATERIALS_BUFFER_BYTES, drawer.thin_values ) && materials_send ( drawer, list, &cards, MATERIALS_BUFFER_BYTES, drawer.card_values );

	drawer.filled = fine;

	return fine;

}

bool graphics::meshes_sky_draw ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, float pixels_high, const mesh_light& light ) {

	float sky [ MESH_SKY_DRAW_DATA / 4 ] = { };
	gpu::bind_set pictured = skies_set ( drawer );

	skies_data ( light, view_projection, eye, sky );

	if ( light.air.on ) {

		const float toward [ 3 ] = { sky [ 12 ], sky [ 13 ], sky [ 14 ] };

		air_knobs ( light.air, toward, sky );

	} else if ( skies_ready ( drawer, light ) ) {

		float turn = light.sky_turn * stock::pi_float / 180.0f;

		sky [ 3 ] = stock::cos ( turn );
		sky [ 7 ] = stock::sin ( turn );
		sky [ 11 ] = light.sky_intensity;
		sky [ 19 ] = 0.0f;

	}

	bool fine = pictured.value && gpu::pipeline_set ( list, sampling_take ( drawer.on, drawer.sky_pipeline, drawer.samples ) ) && gpu::bind_set_use ( list, 1, pictured ) && gpu::draw_data ( list, sky, MESH_SKY_DRAW_DATA ) && gpu::draw ( list, 3 );

	if ( !light.night.on )
		return fine;

	return fine && ( drawer.nights.on.value || nights_begin ( drawer.nights, drawer.on, drawer.sky_pipeline.desc.colors [ 0 ], drawer.sky_pipeline.desc.depth, drawer.problem ) ) && nights_draw ( drawer.nights, list, light.night, sky, pixels_high, drawer.samples );

}

void graphics::meshes_constants ( const float* view_projection, const float* eye, const mesh_light& light, float* out ) {

	stock::bytes_copy ( out, view_projection, 64 );

	for ( int32_t i = 0; i < 3; i++ ) {

		out [ 16 + i ] = light.sun [ i ];
		out [ 20 + i ] = light.sun_color [ i ];
		out [ 24 + i ] = light.ambient [ i ];
		out [ 28 + i ] = eye [ i ];

	}

	for ( int32_t i = 19; i < 32; i += 4 )
		out [ i ] = 0.0f;

}

bool graphics::meshes_lamps_write ( mesh_drawer& drawer, const float* view_projection, const float* eye, const mesh_light& light, int64_t& offset, float& shade ) {

	float head [ MESH_LIGHT_HEAD_BYTES / 4 ] = { };

	lamps_sort ( view_projection, eye, drawer.surfacing || drawer.marking || drawer.glossing ? drawer.no_lamps : light.lamps, drawer.grid );

	int32_t lamps = drawer.grid.ends.count ( );
	int64_t cells_at = MESH_LAMPS_AT * 16 + static_cast < int64_t > ( lamps ) * MESH_LAMP_BYTES;

	int64_t tiles_at = cells_at + lamps_bytes ( drawer.grid );
	int64_t tile_bytes = static_cast < int64_t > ( light.lamp_tiles.count ( ) ) * static_cast < int64_t > ( sizeof ( lamp_tile ) );
	int64_t rooms_at = tiles_at + tile_bytes;
	int64_t silvers_at = rooms_at + surrounds_bytes ( light );
	int64_t dots_at = silvers_at + silvers_bytes ( drawer.silvers );
	int64_t bytes = dots_at + dotting_bytes ( drawer.baked.grids );

	drawer.lamp_size = MESH_LIGHT_BYTES_LEAST;

	drawer.extra_at = ( bytes + 15 ) / 16 * 16;
	bytes = drawer.extra_at + drawer.extra_bytes;

	while ( drawer.lamp_size < bytes )
		drawer.lamp_size *= 2;

	uint8_t* into = instances_take ( drawer.on, drawer.lamp_memory, drawer.lamp_size, offset );

	if ( !into )
		return false;

	meshes_light_head ( light, head );

	if ( drawer.overcasts ) {

		head [ MESH_LIGHT_PANORAMA * 4 ] = 1.0f;
		head [ MESH_LIGHT_PANORAMA * 4 + 2 ] = static_cast < float > ( OVERCAST_WIDE ) / stock::pi_float;
		head [ MESH_LIGHT_PANORAMA * 4 + 3 ] = 1.0f;
		head [ ( MESH_LIGHT_SKY + 1 ) * 4 + 3 ] = 2.0f;

	} else if ( skies_ready ( drawer, light ) ) {

		const float* lit = light.air.on ? drawer.air.lit : drawer.sky_sh;
		float turn = light.sky_turn * stock::pi_float / 180.0f;

		for ( int32_t k = 0; k < MESH_SH_TERMS; k++ )
			for ( int32_t c = 0; c < 3; c++ )
				head [ ( MESH_LIGHT_SH + k ) * 4 + c ] = lit [ k * 3 + c ] * light.sky_intensity;

		head [ MESH_LIGHT_PANORAMA * 4 ] = stock::cos ( turn );
		head [ MESH_LIGHT_PANORAMA * 4 + 1 ] = stock::sin ( turn );
		head [ MESH_LIGHT_PANORAMA * 4 + 2 ] = static_cast < float > ( light.air.on ? AIR_PANORAMA_WIDE : drawer.sky_wide ) / stock::pi_float;
		head [ MESH_LIGHT_PANORAMA * 4 + 3 ] = light.sky_intensity;

	}

	for ( int32_t i = 0; i < 4; i++ )
		head [ MESH_LIGHT_GRID * 4 + i ] = drawer.grid.ahead [ i ];

	head [ ( MESH_LIGHT_GRID + 1 ) * 4 ] = drawer.grid.steps;
	head [ ( MESH_LIGHT_GRID + 1 ) * 4 + 1 ] = static_cast < float > ( cells_at / 16 );
	head [ ( MESH_LIGHT_GRID + 1 ) * 4 + 2 ] = drawer.grid.touched.empty ( ) ? 0.0f : drawer.grid.flat ? 2.0f : 1.0f;
	head [ ( MESH_LIGHT_GRID + 1 ) * 4 + 3 ] = drawer.grid.start;
	head [ MESH_LIGHT_BEHIND * 4 + 3 ] = drawer.behind ? static_cast < float > ( drawer.behind->pass.height ) : 0.0f;
	head [ MESH_LIGHT_SETUP * 4 ] = drawer.finer;
	shade = lampshades_sun ( drawer, light, head );

	if ( drawer.surfacing )
		head [ MESH_LIGHT_OUTPUT * 4 ] = static_cast < float > ( MESH_OUTPUT_SURFACE );
	else if ( drawer.spreading )
		head [ MESH_LIGHT_OUTPUT * 4 ] = static_cast < float > ( MESH_OUTPUT_SOFT );
	else if ( drawer.marking )
		head [ MESH_LIGHT_OUTPUT * 4 ] = static_cast < float > ( MESH_OUTPUT_MARKS );
	else if ( drawer.glossing )
		head [ MESH_LIGHT_OUTPUT * 4 ] = static_cast < float > ( MESH_OUTPUT_GLOSS );

	if ( drawer.meeting != meeting_kind::NONE )
		head [ MESH_LIGHT_SETUP * 4 + 1 ] = 0.0f;

	if ( drawer.nearby )
		creases_head ( *drawer.nearby, view_projection, eye, light.sun_contact, head + MESH_LIGHT_NEARBY * 4 );

	if ( drawer.meeting != meeting_kind::NONE )
		head [ MESH_LIGHT_NEARBY * 4 + 7 ] = 0.0f;

	if ( drawer.mirror.before )
		mirrors_head ( drawer.mirror, light.origin, head + MESH_LIGHT_MIRROR * 4 );

	fogs_head ( light, head + MESH_LIGHT_FOG * 4 );
	stock::bytes_copy ( into, head, MESH_LIGHT_HEAD_BYTES );
	float rings [ MESH_LIGHT_RINGS_FLOATS ];

	meshes_rings_head ( light, rings );
	stock::bytes_copy ( into + MESH_LIGHT_RINGS_FAR * 16, rings, sizeof ( rings ) );

	const float more [ 4 ] = { light.sun_wide, static_cast < float > ( light.rooms.count ( ) ), static_cast < float > ( rooms_at / 16 ), drawer.spread.value ? 1.0f : 0.0f };
	const cloud_shadow& cloud = drawer.shading;
	const float clouds [ 8 ] = { cloud.low, cloud.thick, 1.0f / cloud.wide, cloud.strength, cloud.middle [ 0 ], cloud.middle [ 1 ], cloud.lean [ 0 ], cloud.lean [ 1 ] };
	const float quality [ 4 ] = { light.quality, drawer.traced.value ? drawer.mirror.settings.rays_rough : 0.0f, drawer.meeting == meeting_kind::NONE ? drawer.mirror.settings.strength : static_cast < float > ( static_cast < int32_t > ( drawer.meeting ) - static_cast < int32_t > ( meeting_kind::MIRROR ) ), static_cast < float > ( drawer.extra_at / 16 ) };
	const float spill [ 4 ] = { drawer.spilled.value ? drawer.spill : 0.0f, drawer.sunned.value ? ( drawer.sun_lacking ? 2.0f : 1.0f ) : 0.0f, static_cast < float > ( drawer.met_turn ), drawer.meeting == meeting_kind::NONE ? 0.0f : drawer.met_spill };

	const float sampled [ 4 ] = { static_cast < float > ( drawer.samples ), drawer.silvers ? static_cast < float > ( drawer.silvers->looks.count ( ) ) : 0.0f, static_cast < float > ( silvers_at / 16 ), drawer.baked.grids.empty ( ) || drawer.baked.strength <= 0.0f ? 0.0f : static_cast < float > ( dots_at / 16 ) + static_cast < float > ( drawer.baked.grids.count ( ) ) / 32.0f };

	stock::bytes_copy ( into + MESH_LIGHT_MORE * 16, more, sizeof ( more ) );
	stock::bytes_copy ( into + MESH_LIGHT_CLOUDS * 16, clouds, sizeof ( clouds ) );
	stock::bytes_copy ( into + MESH_LIGHT_QUALITY * 16, quality, sizeof ( quality ) );
	stock::bytes_copy ( into + MESH_LIGHT_SPILL * 16, spill, sizeof ( spill ) );
	stock::bytes_copy ( into + MESH_LIGHT_SAMPLES * 16, sampled, sizeof ( sampled ) );

	for ( int32_t i = 0; i < lamps; i++ ) {

		float written [ MESH_LAMP_BYTES / 4 ] = { };

		meshes_lamp_write ( light.lamps [ i ], written );
		lampshades_lamp ( drawer, light.lamps [ i ], written );
		written [ 15 ] += showing_holds ( drawer.baked, light.lamps [ i ].baked ) ? MESH_LAMP_BAKED : 0.0f;

		if ( light.lamps [ i ].shadow_tiles > 0 )
			written [ 13 ] = static_cast < float > ( tiles_at / 16 + light.lamps [ i ].shadow_first * MESH_LAMP_TILE_ROWS );
		stock::bytes_copy ( into + MESH_LAMPS_AT * 16 + static_cast < int64_t > ( i ) * MESH_LAMP_BYTES, written, MESH_LAMP_BYTES );

	}

	for ( int32_t slot = 0; drawer.lamped.value && drawer.lamped_by && slot < LAMPING_MOST; slot++ ) {

		if ( !drawer.lamped_by->held [ slot ] || drawer.lamped_by->at [ slot ] >= lamps )
			continue;

		float* tiles = reinterpret_cast < float* > ( into + MESH_LAMPS_AT * 16 + static_cast < int64_t > ( drawer.lamped_by->at [ slot ] ) * MESH_LAMP_BYTES ) + 14;

		*tiles = meshes_lamp_tiles ( light.lamps [ drawer.lamped_by->at [ slot ] ] ) + static_cast < float > ( slot + 1 + ( drawer.sun_lacking ? LAMPING_LACKS : 0 ) ) / LAMPING_SLOTS;

	}

	for ( int32_t i = 0; drawer.crowded.value && drawer.crowded_by && i < drawer.crowded_by->at.count ( ); i++ ) {

		int32_t at = drawer.crowded_by->at [ i ];

		if ( at < lamps )
			reinterpret_cast < float* > ( into + MESH_LAMPS_AT * 16 + static_cast < int64_t > ( at ) * MESH_LAMP_BYTES ) [ 14 ] = meshes_lamp_tiles ( light.lamps [ at ] ) + static_cast < float > ( CROWDING_MARK + ( drawer.sun_lacking ? LAMPING_LACKS : 0 ) ) / LAMPING_SLOTS;

	}

	lamps_write ( drawer.grid, reinterpret_cast < float* > ( into + cells_at ) );
	stock::bytes_copy ( into + tiles_at, light.lamp_tiles.data ( ), tile_bytes );
	surrounds_write ( drawer, light, reinterpret_cast < float* > ( into + rooms_at ) );
	silvers_write ( drawer.silvers, reinterpret_cast < float* > ( into + silvers_at ) );
	dotting_write ( drawer.baked.grids, drawer.baked.corners, light.origin, drawer.baked.strength, reinterpret_cast < float* > ( into + dots_at ) );

	drawer.extra = reinterpret_cast < float* > ( into + drawer.extra_at );

	return true;

}

bool graphics::meshes_standing_draw ( mesh_drawer& drawer, gpu::commands list, const float* eye, float pixels_high, const mesh_light& light, const solid_batch& standing, gpu::bind_set lamps, const float* constants ) {

	standing_view kept;

	kept.batch = &standing;
	kept.solids = &drawer.solids;
	kept.points = drawer.points;
	kept.indices = drawer.indices;
	kept.lamps = lamps;
	kept.materials = &drawer.kept_looks;
	kept.pipelines = &drawer.kept_pipelines;
	kept.merged = &drawer.palettes.merged;
	kept.shared = palettes_set ( drawer, standing );

	if ( kept.shared.value )
		kept.shared_pipeline = sampling_take ( drawer.on, drawer.palettes.mesh, drawer.samples, drawer.way );

	kept.origin = light.origin;
	kept.eye = eye;
	kept.sees = light.sees;
	kept.reach = wind_reach_most ( drawer, standing );
	kept.hides = drawer.repeats.cut.hides;
	kept.pixels_high = pixels_high * stock::sqrt ( static_cast < float > ( drawer.samples ) );

	if ( !eclipses_still ( drawer, kept ) )
		return standing_draw ( drawer.standing, list, kept, constants );

	standing_store& store = *standing_store_find ( drawer.standing, standing );

	if ( drawer.eclipse.glassy ) {

		kept.only = &drawer.eclipse.glass;
		standing_pick ( drawer.standing, store, kept, constants );

	}

	const ledger_view& ledger = drawer.eclipsed->ledger;
	bool noted = ledger.told && !drawer.surfacing && !drawer.spreading && !drawer.marking && !drawer.glossing && drawer.meeting == meeting_kind::NONE && drawer.samples == ledger.samples;

	if ( noted && !ledgers_draw ( drawer, list, ledger, kept, store, constants ) )
		return false;

	return sifting_draw ( drawer.on, list, drawer.eclipsed->still, kept, store, constants, drawer.samples == drawer.eclipsed->samples ? sift_part::ALL : sift_part::NEARBY, noted );

}

bool graphics::meshes_backdrop_draw ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, float pixels_high, const mesh_light& light ) {

	drawer.airy = light.air.on;

	bool solids = drawer.surfacing || drawer.spreading || drawer.marking || drawer.glossing;

	if ( light.sky && !solids && !meshes_sky_draw ( drawer, list, view_projection, eye, pixels_high, light ) )
		return false;

	if ( light.fog.density > 0.0f && light.output == MESH_OUTPUT_LIT && !solids && !fogs_draw_sky ( drawer, list, light, view_projection, eye ) )
		return false;

	if ( drawer.clouded && !solids && !clouds_draw_sky ( *drawer.clouds, list, *drawer.clouded, drawer.samples ) )
		return false;

	return true;

}

bool graphics::meshes_draw ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, float pixels_high, const mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	return meshes_backdrop_draw ( drawer, list, view_projection, eye, pixels_high, light ) && meshes_bodies_draw ( drawer, list, view_projection, eye, pixels_high, light, standing, items, count );

}

const graphics::mesh_model_slot* graphics::meshes_wall ( const mesh_drawer& drawer, const mesh_item& item ) {

	if ( item.file.empty ( ) || item.sheet.get ( ) || item.animated || item.liquid || !item.pose.empty ( ) || !item.weights.empty ( ) || !item.materials.empty ( ) || item.cutout > 0.0f || item.blend != MESH_BLEND_OPAQUE )
		return nullptr;

	int32_t slot = meshes_file_find ( drawer, item.file );

	if ( slot < 0 || drawer.files [ slot ].cores.empty ( ) || meshes_carded ( drawer, item, false ) || !materials_wall ( drawer, item.material ) )
		return nullptr;

	const mesh_model_slot& file = drawer.files [ slot ];
	float allowed = details_allowed ( drawer.details, item.model, file.low, file.high );

	for ( const models::model_part& part : file.parts )
		for ( int32_t i = 0; i < part.level_count; i++ )
			for ( const models::model_core& core : file.cores )
				if ( part.levels [ i ].error <= allowed && part.levels [ i ].error >= core.margin )
					return nullptr;

	return &file;

}

void graphics::meshes_shroud ( mesh_drawer& drawer, const float* view_projection, const float* eye, const mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	if ( !standing || !drawer.detail.hide || drawer.way != sampling_way::PLAIN )
		return;

	drawer.repeats.cut.sees = light.sees;

	uint64_t key = stock::hash_bytes ( view_projection, 64, stock::hash_bytes ( light.origin, 24, stock::hash_bytes ( eye, 12, standing->change + materials_walls ( drawer, *standing, drawer.walls ) ) ) );

	key = stock::hash_bytes ( &light.sees, 4, stock::hash_bytes ( &standing->serial, 8, key ) );

	drawer.wall_items.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		const mesh_model_slot* file = ( items [ i ].layers & light.sees ) != 0 ? meshes_wall ( drawer, items [ i ] ) : nullptr;

		if ( !file )
			continue;

		drawer.wall_items.push ( i );
		key = stock::hash_bytes ( items [ i ].model, 64, stock::hash_bytes ( file->cores.data ( ), static_cast < int64_t > ( file->cores.count ( ) ) * static_cast < int64_t > ( sizeof ( models::model_core ) ), key ) );

	}

	if ( key != drawer.hides.key ) {

		if ( shrouding_begin ( drawer.hides, view_projection, eye ) ) {

			batches_shroud ( *standing, light.origin, drawer.repeats.cut, drawer.walls, drawer.hides );

			for ( int32_t i : drawer.wall_items )
				for ( const models::model_core& core : drawer.files [ meshes_file_find ( drawer, items [ i ].file ) ].cores )
					shrouding_offer_core ( drawer.hides, items [ i ].model, core.low, core.high );

			shrouding_fill ( drawer.hides );

		}

		drawer.hides.key = key;

	}

	drawer.repeats.cut.hides = drawer.hides.on ? &drawer.hides : nullptr;

}

bool graphics::meshes_bodies_draw ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, float pixels_high, const mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	bool solids = drawer.surfacing || drawer.spreading || drawer.marking;

	drawer.way = solids || drawer.glossing ? sampling_way::PLAIN : reveals_way ( light.output );
	drawer.airy = light.air.on;

	bool laid = !solids && drawer.splats && drawer.laid.items && !drawer.laid.items->empty ( );

	if ( count <= 0 && !standing && !laid )
		return true;

	details_view ( view_projection, pixels_high, drawer.detail.error, drawer.detail.fade, drawer.details );
	batches_cut ( view_projection, eye, pixels_high, drawer.repeats.cut );
	drawer.repeats.cut.sees = light.sees;
	eclipses_fits ( drawer, view_projection, eye, pixels_high, light, standing, items, count );

	if ( !drawer.eclipse.fits )
		meshes_shroud ( drawer, view_projection, eye, light, standing, items, count );

	float constants [ MESH_DRAW_DATA / 4 ];
	int64_t lamp_offset = 0;

	meshes_constants ( view_projection, eye, light, constants );

	if ( !meshes_lamps_write ( drawer, view_projection, eye, light, lamp_offset, constants [ 31 ] ) )
		return false;

	gpu::bind_set lamp_set = meshes_lamp_set ( drawer, lamp_offset, gpu::texture ( ) );
	gpu::bind_set plain = meshes_plain_set ( drawer, false );
	bool fine = lamp_set.value && plain.value && ( !standing || ( materials_sets ( drawer, *standing, false ) && meshes_standing_draw ( drawer, list, eye, pixels_high, light, *standing, lamp_set, constants ) ) );

	fine = fine && gpu::pipeline_set ( list, sampling_take ( drawer.on, drawer.opaque, drawer.samples, drawer.way ) ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 1, lamp_set ) && gpu::bind_set_use ( list, 2, plain ) && gpu::vertices_set ( list, 0, drawer.points, 0 ) && gpu::indices_set ( list, drawer.indices, 0, true );

	drawer.painting = -1;
	fine = fine && meshes_draw_solids ( drawer, list, items, count, false );

	return fine && meshes_draw_files ( drawer, list, items, count, false, MESH_BLEND_OPAQUE ) && sheets_draw ( drawer, list, items, count, false ) && meshes_draw_pictures ( drawer, list, items, count, false ) && reliefs_draw ( drawer, list, constants, lamp_set, items, count ) && meshes_draw_skinned ( drawer, list, constants, MESH_DRAW_DATA, lamp_set, items, count, false, MESH_BLEND_OPAQUE ) && ( !drawer.decals || drawer.decals->empty ( ) || decals_draw ( drawer, list, constants, lamp_set, *drawer.decals ) ) && ( !laid || ( laying_points ( drawer, list, constants, lamp_set ) && laying_splats ( drawer, list, constants, lamp_set ) ) ) && ( solids || meshes_draw_blended ( drawer, list, constants, lamp_offset, eye, light.origin, standing, items, count ) );

}

void graphics::meshes_blended_kept ( mesh_drawer& drawer, const double* origin, const solid_batch& standing ) {

	const standing_store* store = standing_store_find ( drawer.standing, standing );

	for ( int32_t m = 1; store && m < standing.materials.count ( ); m++ ) {

		const material_slot* look = materials_find ( drawer, standing.materials [ m ] );

		if ( !look || models::material_solid ( look->look ) )
			continue;

		for ( const auto& level : store->seen.groups [ m ].found ) {

			for ( const stock::list < uint32_t >& found : level ) {

				for ( uint32_t row : found ) {

					const solid_block* block = batches_block ( standing, row );
					const solid_spot& spot = block->spots [ static_cast < int32_t > ( row ) - block->first ];
					const solid_look& kept = block->looks [ static_cast < int32_t > ( row ) - block->first ];
					mesh_item made;

					for ( int32_t c = 0; c < 3; c++ ) {

						stock::bytes_copy ( made.model + c * 4, kept.turn + c * 3, 12 );
						made.model [ 12 + c ] = static_cast < float > ( spot.place [ c ] - origin [ c ] );

					}

					stock::bytes_copy ( made.color, kept.color, 16 );
					stock::bytes_copy ( made.own, kept.own, 16 );
					made.layers = kept.layers;
					made.order = kept.order;
					made.shape = spot.shape;
					made.metal = kept.metal;
					made.rough = kept.rough;
					made.material = standing.materials [ m ];
					drawer.blended_kept.push ( stock::move ( made ) );

				}

			}

		}

	}

}

void graphics::meshes_blended_order ( mesh_drawer& drawer, const float* eye, const double* origin, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	drawer.blended.clear ( );
	drawer.blended_kept.clear ( );

	for ( int32_t& stage : drawer.blended_stages )
		stage = 0;

	if ( standing )
		meshes_blended_kept ( drawer, origin, *standing );

	for ( int32_t i = 0; i < count + drawer.blended_kept.count ( ); i++ ) {

		const mesh_item& one = i < count ? items [ i ] : drawer.blended_kept [ i - count ];
		mesh_layer made;

		if ( meshes_carded ( drawer, one, false ) || materials_blend ( drawer, one ) == MESH_BLEND_OPAQUE )
			continue;

		float dx = one.model [ 12 ] - eye [ 0 ];
		float dy = one.model [ 13 ] - eye [ 1 ];
		float dz = one.model [ 14 ] - eye [ 2 ];

		made.item = &one;
		made.stage = meshes_stage ( drawer, one );
		made.at = i;

		if ( made.stage != MESH_STAGE_MIXED )
			made.far = stock::sqrt ( dx * dx + dy * dy + dz * dz ) + liquids_reach ( drawer, one );

		drawer.blended.push ( made );
		drawer.blended_stages [ made.stage ]++;

	}

	stock::sort_in_place ( drawer.blended, meshes_layer_before );

}

bool graphics::meshes_layer_before ( const mesh_layer& a, const mesh_layer& b ) {

	if ( a.stage != b.stage )
		return a.stage < b.stage;

	if ( a.stage != MESH_STAGE_MIXED && a.item->order != b.item->order )
		return a.item->order < b.item->order;

	return a.far != b.far ? a.far > b.far : a.at < b.at;

}

int32_t graphics::meshes_stage ( const mesh_drawer& drawer, const mesh_item& item ) {

	if ( !drawer.mixing.by || item.liquid || materials_glass ( drawer, item.material ) )
		return MESH_STAGE_SORTED;

	return materials_blend ( drawer, item ) == MESH_BLEND_ADD ? MESH_STAGE_ADDED : MESH_STAGE_MIXED;

}
bool graphics::meshes_draw_blended ( mesh_drawer& drawer, gpu::commands list, const float* constants, int64_t lamp_offset, const float* eye, const double* origin, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	meshes_blended_order ( drawer, eye, origin, standing, items, count );

	if ( drawer.blended.empty ( ) )
		return true;

	overlaps_order ( drawer, constants );

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( drawer.blended.count ( ) ) * MESH_INSTANCE_BYTES, offset );

	if ( !into )
		return false;

	for ( int32_t k = 0; k < drawer.blended.count ( ); k++ ) {

		const mesh_item& one = *drawer.leveled [ k ];
		mesh_instance made = meshes_instance ( one );

		wind_place ( drawer, one, -0.5f, one.shape == solid::PLANE ? -0.5f : 0.5f, made );
		stock::bytes_copy ( into + static_cast < int64_t > ( k ) * MESH_INSTANCE_BYTES, &made, MESH_INSTANCE_BYTES );

	}

	gpu::buffer instances = drawer.instances.buffer;
	const int32_t* stages = drawer.blended_stages;
	int32_t mixed = stages [ MESH_STAGE_SORTED ] + stages [ MESH_STAGE_MIXED ];
	bool fine = meshes_draw_layers ( drawer, list, constants, lamp_offset, instances, offset, 0, stages [ MESH_STAGE_SORTED ] );

	if ( fine && stages [ MESH_STAGE_MIXED ] > 0 ) {

		fine = mixing_open ( list, drawer.mixing, drawer.behind->pass, drawer.samples );
		drawer.mixing_open = true;
		fine = fine && meshes_draw_layers ( drawer, list, constants, lamp_offset, instances, offset, stages [ MESH_STAGE_SORTED ], mixed );
		drawer.mixing_open = false;
		fine = fine && mixing_close ( list, drawer.mixing, drawer.behind->pass, drawer.samples );

	}

	return fine && meshes_draw_layers ( drawer, list, constants, lamp_offset, instances, offset, mixed, drawer.blended.count ( ) );

}

bool graphics::meshes_draw_layers ( mesh_drawer& drawer, gpu::commands list, const float* constants, int64_t lamp_offset, gpu::buffer instances, int64_t offset, int32_t from, int32_t end ) {

	gpu::bind_set lamps = meshes_lamp_set ( drawer, lamp_offset, gpu::texture ( ) );
	int32_t taken = -1;
	bool fine = true;

	while ( fine && from < end ) {

		const mesh_item& first = *drawer.leveled [ from ];
		const mesh_sheet* sheet = first.sheet.get ( );
		const sheet_place* place = sheet && !sheet->corners.empty ( ) ? sheets_put ( drawer, *sheet ) : nullptr;
		bool filed = !first.file.empty ( ) && !sheet;
		int32_t blend = materials_blend ( drawer, first );
		int32_t sides = materials_sides ( drawer, first );
		int32_t paint = materials_paint ( drawer, first.material );
		int32_t until = from + 1;
		bool glass = materials_glass ( drawer, first.material );

		if ( glass && drawer.behind && drawer.levels [ from ] != taken ) {

			if ( !behind_take ( list, *drawer.behind ) )
				return false;

			taken = drawer.levels [ from ];
			lamps = meshes_lamp_set ( drawer, lamp_offset, drawer.behind->into->picture );

		}

		while ( until < end && drawer.levels [ until ] == drawer.levels [ from ] && first.file.empty ( ) && meshes_draw_alike ( first, *drawer.leveled [ until ] ) && materials_sides ( drawer, *drawer.leveled [ until ] ) == sides )
			until++;

		if ( first.ribbon_count > 0 ) {

			drawer.painting = -1;
			fine = ribbons_draw ( drawer, list, constants, lamps, first );
			from = until;

			continue;

		}

		sampled_pipeline& plain = blend == MESH_BLEND_ADD ? drawer.shine [ sides ] : drawer.mixing_open ? drawer.mixed [ sides ] : drawer.glass [ sides ];
		gpu::bind_set look = filed ? gpu::bind_set ( ) : meshes_item_set ( drawer, first, false );
		const solid_range& range = drawer.solids.ranges [ 0 ] [ static_cast < int32_t > ( first.shape ) ];
		bool mirrored = materials_mirrored ( first );

		for ( int32_t turn = 0; fine && turn < ( first.liquid ? 2 : 1 ); turn++ ) {

			gpu::pipeline pipeline = first.liquid ? liquids_take ( drawer, paint, plain, ( turn == 1 ) != mirrored ? liquid_faces::BACKS : liquid_faces::FRONTS ) : paints_take ( drawer, paint, plain );

			drawer.painting = first.liquid ? liquids_key ( paint ) : paint;
			fine = gpu::pipeline_set ( list, pipeline ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 1, lamps );

			if ( filed ) {

				fine = fine && meshes_draw_files ( drawer, list, &first, 1, false, blend );

				continue;

			}

			if ( !look.value || ( sheet && !place ) )
				continue;

			fine = fine && gpu::bind_set_use ( list, 2, look ) && gpu::vertices_set ( list, 1, instances, offset );

			if ( place )
				fine = fine && gpu::vertices_set ( list, 0, place->buffer, place->points ) && gpu::indices_set ( list, place->buffer, place->corners, true ) && gpu::draw_indexed ( list, first.sheet_count > 0 ? first.sheet_count : sheet->corners.count ( ), 1, first.sheet_first, 0, from );
			else
				fine = fine && gpu::vertices_set ( list, 0, drawer.points, 0 ) && gpu::indices_set ( list, drawer.indices, 0, true ) && gpu::draw_indexed ( list, range.index_count, until - from, range.first_index, 0, from );
			drawer.draws++;

		}

		if ( filed )
			fine = fine && meshes_draw_skinned ( drawer, list, constants, MESH_DRAW_DATA, lamps, &first, 1, false, blend );

		from = until;

	}

	return fine;

}

bool graphics::meshes_draw_alike ( const mesh_item& a, const mesh_item& b ) {

	return a.ribbon_count == 0 && b.ribbon_count == 0 && !a.liquid && !b.liquid && !a.sheet.get ( ) && !b.sheet.get ( ) && a.blend == b.blend && a.shape == b.shape && a.round == b.round && a.picture == b.picture && a.material == b.material && b.file.empty ( );

}