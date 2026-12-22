#include "graphics/meshes/meshes.h"
#include "graphics/slices/slices.h"
#include "graphics/shaders/shaders.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "tools/profiler/marks/marks.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"
#include "models/loading/loading.h"
#include "image/png/png.h"
#include "image/jpeg/jpeg.h"
#include "image/tga/tga.h"
#include "image/bmp/bmp.h"
#include "image/hdr/hdr.h"
#include "os/files/files/files.h"
#include "stock/math/half/half.h"
#include "stock/strings/writer/writer.h"
#include "image/convert/convert.h"
#include "image/resize/resize.h"
#include "gpu/device/device.h"

constinit const char* const graphics::mesh_shader_source =
	"struct mesh_point {\n"
	"\tfloat3 position;\n"
	"\tfloat3 normal;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 tangent;\n"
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
	"[pass] texture2d mesh_shadow;\n"
	"[pass] sampler mesh_shadow_filter;\n"
	"[pass] texture2d mesh_lamp_shadow;\n"
	"[pass] texture2d mesh_sky;\n"
	"[pass] sampler mesh_sky_filter;\n"
	"[material] texture2d mesh_picture;\n"
	"[material] texture2d mesh_bumps;\n"
	"[material] texture2d mesh_finish;\n"
	"[material] texture2d mesh_glow;\n"
	"[material] texture2d mesh_shade;\n"
	"[material] sampler mesh_picture_filter;\n"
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
	"}\n"
	"\n"
	"float3 mesh_shade ( float3 n, float3 v, float3 l, float3 base, float metal, float rough ) {\n"
	"\tfloat3 h = normalize ( l + v );\n"
	"\tfloat nl = max ( dot ( n, l ), 0.0 );\n"
	"\tfloat nv = max ( dot ( n, v ), 0.0001 );\n"
	"\tfloat nh = max ( dot ( n, h ), 0.0 );\n"
	"\tfloat vh = max ( dot ( v, h ), 0.0 );\n"
	"\tfloat a = max ( rough * rough, 0.002 );\n"
	"\tfloat a2 = a * a;\n"
	"\tfloat d = nh * nh * ( a2 - 1.0 ) + 1.0;\n"
	"\tfloat spread = a2 / ( 3.14159265 * d * d );\n"
	"\tfloat k = ( rough + 1.0 ) * ( rough + 1.0 ) / 8.0;\n"
	"\tfloat from_eye = nv / ( nv * ( 1.0 - k ) + k );\n"
	"\tfloat from_light = nl / ( nl * ( 1.0 - k ) + k );\n"
	"\tfloat3 f0 = lerp ( float3 ( 0.04 ), base, metal );\n"
	"\tfloat3 fresnel = f0 + ( float3 ( 1.0 ) - f0 ) * pow ( 1.0 - vh, 5.0 );\n"
	"\tfloat3 mirror = fresnel * ( spread * from_eye * from_light / max ( 4.0 * nl * nv, 0.0001 ) );\n"
	"\tfloat3 diffuse = ( float3 ( 1.0 ) - fresnel ) * ( 1.0 - metal ) * base;\n"
	"\treturn ( diffuse + mirror * 3.14159265 ) * nl;\n"
	"}\n"
	"\n"
	"vertex mesh_to_pixel mesh_vertex ( mesh_point point, mesh_instance from ) {\n"
	"\tmesh_to_pixel out;\n"
	"\tfloat4 world = from.across * point.position.x + from.up * point.position.y + from.forward * point.position.z + from.place;\n"
	"\tout.position = mesh_camera.view_projection * world;\n"
	"\tfloat4 turned = from.across * point.normal.x + from.up * point.normal.y + from.forward * point.normal.z;\n"
	"\tout.normal = turned.xyz;\n"
	"\tout.world = world.xyz;\n"
	"\tout.color = from.color;\n"
	"\tout.uv = point.uv;\n"
	"\tout.finish = from.surface;\n"
	"\tfloat4 along = from.across * point.tangent.x + from.up * point.tangent.y + from.forward * point.tangent.z;\n"
	"\tout.tangent = float4 ( along.xyz, point.tangent.w );\n"
	"\tout.glow = from.glow;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float4 mesh_surface ( mesh_to_pixel from ) {\n"
	"\tfloat4 base = from.color * sample ( mesh_picture, mesh_picture_filter, from.uv );\n"
	"\tif ( from.finish.w > 0 && base.a < from.finish.w )\n"
	"\t\tdiscard;\n"
	"\tfloat4 worn = sample ( mesh_finish, mesh_picture_filter, from.uv );\n"
	"\tfloat3 bump = sample ( mesh_bumps, mesh_picture_filter, from.uv ).xyz * 2.0 - 1.0;\n"
	"\tfloat3 n = normalize ( from.normal );\n"
	"\tfloat3 toward = normalize ( -mesh_camera.sun.xyz );\n"
	"\tfloat3 seen = normalize ( mesh_camera.eye.xyz - from.world );\n"
	"\tif ( dot ( n, seen ) < 0 )\n"
	"\t\tn = -n;\n"
	"\tfloat3 t = from.tangent.xyz - n * dot ( n, from.tangent.xyz );\n"
	"\tif ( dot ( t, t ) > 0.000001 ) {\n"
	"\t\tt = normalize ( t );\n"
	"\t\tfloat3 b = cross ( n, t ) * ( from.tangent.w < 0 ? -1.0 : 1.0 );\n"
	"\t\tn = normalize ( t * ( bump.x * from.finish.z ) + b * ( bump.y * from.finish.z ) + n * bump.z );\n"
	"\t}\n"
	"\tfloat4 output = mesh_lamps [ 34u ];\n"
	"\tif ( output.x > 0.5 ) {\n"
	"\t\tif ( output.x < 1.5 )\n"
	"\t\t\treturn float4 ( base.rgb + from.glow.rgb * sample ( mesh_glow, mesh_picture_filter, from.uv ).rgb, base.a );\n"
	"\t\tif ( output.x < 2.5 )\n"
	"\t\t\treturn float4 ( n * 0.5 + 0.5, base.a );\n"
	"\t\tfloat4 axis = mesh_lamps [ 35u ];\n"
	"\t\tfloat depth = ( dot ( from.world, axis.xyz ) - axis.w ) * output.y;\n"
	"\t\treturn float4 ( depth, depth, depth, base.a );\n"
	"\t}\n"
	"\tfloat lit = max ( dot ( n, toward ), 0.0 );\n"
	"\tfloat unshaded = 1.0;\n"
	"\tfloat4 setup = mesh_lamps [ 16u ];\n"
	"\tif ( setup.x > 0.5 && lit > 0 ) {\n"
	"\t\tuint rings = uint ( setup.y );\n"
	"\t\tfloat left = 1.0;\n"
	"\t\tunshaded = 0.0;\n"
	"\t\tfor ( uint c = 0u; c < rings; c++ ) {\n"
	"\t\t\tfloat4 knobs = mesh_lamps [ 17u + c ];\n"
	"\t\t\tfloat4x4 caster = float4x4 ( mesh_lamps [ c * 4u ], mesh_lamps [ c * 4u + 1u ], mesh_lamps [ c * 4u + 2u ], mesh_lamps [ c * 4u + 3u ] );\n"
	"\t\t\tfloat4 by_sun = caster * float4 ( from.world + n * knobs.x, 1 );\n"
	"\t\t\tfloat2 tile_uv = float2 ( by_sun.x * 0.5 + 0.5, 0.5 - by_sun.y * 0.5 );\n"
	"\t\t\tif ( tile_uv.x > knobs.z && tile_uv.x < 1.0 - knobs.z && tile_uv.y > knobs.z && tile_uv.y < 1.0 - knobs.z && by_sun.z > 0 && by_sun.z < 1 ) {\n"
	"\t\t\t\tfloat2 corner = float2 ( float ( c & 1u ), float ( c >> 1u ) ) * 0.5;\n"
	"\t\t\t\tfloat open = 0;\n"
	"\t\t\t\tfor ( int dy = -1; dy <= 1; dy++ ) {\n"
	"\t\t\t\t\tfor ( int dx = -1; dx <= 1; dx++ ) {\n"
	"\t\t\t\t\t\tfloat nearest = sample_level ( mesh_shadow, mesh_shadow_filter, corner + ( tile_uv + float2 ( float ( dx ), float ( dy ) ) * knobs.w ) * 0.5, 0 ).r;\n"
	"\t\t\t\t\t\topen += nearest > by_sun.z + knobs.y ? 0.0 : 1.0;\n"
	"\t\t\t\t\t}\n"
	"\t\t\t\t}\n"
	"\t\t\t\tfloat2 off = abs ( tile_uv - float2 ( 0.5 ) ) / ( 0.5 - knobs.z );\n"
	"\t\t\t\tfloat share = left * clamp ( ( 1.0 - max ( off.x, off.y ) ) * setup.z, 0.0, 1.0 );\n"
	"\t\t\t\tunshaded += share * open / 9.0;\n"
	"\t\t\t\tleft -= share;\n"
	"\t\t\t\tif ( left <= 0.0 )\n"
	"\t\t\t\t\tbreak;\n"
	"\t\t\t}\n"
	"\t\t}\n"
	"\t\tunshaded += left;\n"
	"\t}\n"
	"\tfloat metal = clamp ( from.finish.x * worn.b, 0.0, 1.0 );\n"
	"\tfloat rough = clamp ( from.finish.y * worn.g, 0.04, 1.0 );\n"
	"\tfloat sky = 0.5 + 0.5 * n.y;\n"
	"\tfloat3 f0 = lerp ( float3 ( 0.04 ), base.rgb, metal );\n"
	"\tfloat3 bounce = reflect ( -seen, n );\n"
	"\tfloat4 sky_top = mesh_lamps [ 21u ];\n"
	"\tfloat4 sky_mid = mesh_lamps [ 22u ];\n"
	"\tfloat4 sky_low = mesh_lamps [ 23u ];\n"
	"\tfloat3 sky_seen = mesh_camera.ambient.rgb * lerp ( 0.35, 1.4, smoothstep ( -0.3, 0.7, bounce.y ) );\n"
	"\tfloat3 lit_sky = mesh_camera.ambient.rgb * ( 0.6 + 0.4 * sky );\n"
	"\tif ( sky_mid.w > 0.5 ) {\n"
	"\t\tfloat3 middle = ( sky_top.rgb + sky_mid.rgb * 2.0 + sky_low.rgb ) * 0.25;\n"
	"\t\tfloat3 above = n.y >= 0 ? lerp ( sky_mid.rgb, sky_top.rgb, n.y ) : lerp ( sky_mid.rgb, sky_low.rgb, -n.y );\n"
	"\t\tfloat3 straight = bounce.y >= 0 ? lerp ( sky_mid.rgb, sky_top.rgb, sqrt ( bounce.y ) ) : lerp ( sky_mid.rgb, sky_low.rgb, sqrt ( -bounce.y ) );\n"
	"\t\tlit_sky = lerp ( middle, above, 0.6 ) * sky_top.w;\n"
	"\t\tsky_seen = lerp ( straight, middle, rough );\n"
	"\t}\n"
	"\tfloat4 panorama = mesh_lamps [ 33u ];\n"
	"\tif ( panorama.w > 0 ) {\n"
	"\t\tfloat3 pn = float3 ( n.x * panorama.x - n.z * panorama.y, n.y, n.x * panorama.y + n.z * panorama.x );\n"
	"\t\tfloat3 heard = mesh_lamps [ 24u ].rgb * 0.282095;\n"
	"\t\theard += mesh_lamps [ 25u ].rgb * ( 0.488603 * pn.y ) + mesh_lamps [ 26u ].rgb * ( 0.488603 * pn.z ) + mesh_lamps [ 27u ].rgb * ( 0.488603 * pn.x );\n"
	"\t\theard += mesh_lamps [ 28u ].rgb * ( 1.092548 * pn.x * pn.y ) + mesh_lamps [ 29u ].rgb * ( 1.092548 * pn.y * pn.z ) + mesh_lamps [ 30u ].rgb * ( 0.315392 * ( 3.0 * pn.z * pn.z - 1.0 ) );\n"
	"\t\theard += mesh_lamps [ 31u ].rgb * ( 1.092548 * pn.x * pn.z ) + mesh_lamps [ 32u ].rgb * ( 0.546274 * ( pn.x * pn.x - pn.y * pn.y ) );\n"
	"\t\tlit_sky = max ( heard, float3 ( 0.0 ) ) * sky_top.w;\n"
	"\t\tfloat3 pb = float3 ( bounce.x * panorama.x - bounce.z * panorama.y, bounce.y, bounce.x * panorama.y + bounce.z * panorama.x );\n"
	"\t\tfloat2 at = float2 ( atan2 ( pb.x, -pb.z ) * 0.15915494 + 0.5, acos ( clamp ( pb.y, -1.0, 1.0 ) ) * 0.31830989 );\n"
	"\t\tsky_seen = sample_level ( mesh_sky, mesh_sky_filter, at, rough * panorama.z ).rgb * panorama.w;\n"
	"\t}\n"
	"\tfloat grazing = pow ( 1.0 - max ( dot ( n, seen ), 0.0 ), 5.0 );\n"
	"\tfloat3 sheen = f0 + ( max ( float3 ( 1.0 - rough ), f0 ) - f0 ) * grazing;\n"
	"\tfloat hidden = lerp ( 1.0, sample ( mesh_shade, mesh_picture_filter, from.uv ).r, from.glow.w );\n"
	"\tfloat3 color = ( lit_sky * base.rgb * ( 1.0 - metal ) + sheen * sky_seen * ( 1.0 - rough * 0.7 ) ) * hidden;\n"
	"\tcolor += mesh_shade ( n, seen, toward, base.rgb, metal, rough ) * mesh_camera.sun_color.rgb * unshaded;\n"
	"\tuint count = uint ( mesh_camera.eye.w );\n"
	"\tfor ( uint k = 0u; k < count; k++ ) {\n"
	"\t\tfloat4 place = mesh_lamps [ 36u + k * 4u ];\n"
	"\t\tfloat4 tint = mesh_lamps [ 36u + k * 4u + 1u ];\n"
	"\t\tfloat4 aim = mesh_lamps [ 36u + k * 4u + 2u ];\n"
	"\t\tfloat4 edge = mesh_lamps [ 36u + k * 4u + 3u ];\n"
	"\t\tfloat3 to_lamp = place.xyz - from.world;\n"
	"\t\tfloat gap = length ( to_lamp );\n"
	"\t\tif ( gap >= place.w )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat3 l = to_lamp / max ( gap, 0.0001 );\n"
	"\t\tfloat reach = gap / place.w;\n"
	"\t\tfloat window = clamp ( 1.0 - reach * reach * reach * reach, 0.0, 1.0 );\n"
	"\t\tfloat fade = window * window / ( 1.0 + 8.0 * reach * reach );\n"
	"\t\tif ( tint.w > 0.5 )\n"
	"\t\t\tfade = fade * smoothstep ( aim.w, edge.x, dot ( -l, aim.xyz ) );\n"
	"\t\tif ( edge.z > 0.5 && setup.w > 0.5 && fade > 0 ) {\n"
	"\t\t\tfloat3 probe = from.world + n * ( gap * 0.008 + 0.01 );\n"
	"\t\t\tfloat3 away = probe - place.xyz;\n"
	"\t\t\tfloat3 size = abs ( away );\n"
	"\t\t\tuint face = 0u;\n"
	"\t\t\tif ( edge.z > 1.5 )\n"
	"\t\t\t\tface = size.x >= size.y && size.x >= size.z ? ( away.x > 0 ? 0u : 1u ) : ( size.y >= size.z ? ( away.y > 0 ? 2u : 3u ) : ( away.z > 0 ? 4u : 5u ) );\n"
	"\t\t\tuint tile = uint ( edge.y ) + face;\n"
	"\t\t\tfloat4x4 caster = float4x4 ( mesh_lamps [ 292u + tile * 4u ], mesh_lamps [ 293u + tile * 4u ], mesh_lamps [ 294u + tile * 4u ], mesh_lamps [ 295u + tile * 4u ] );\n"
	"\t\t\tfloat4 by_lamp = caster * float4 ( probe, 1 );\n"
	"\t\t\tfloat2 tile_uv = float2 ( by_lamp.x / by_lamp.w * 0.5 + 0.5, 0.5 - by_lamp.y / by_lamp.w * 0.5 );\n"
	"\t\t\tfloat2 corner = float2 ( float ( tile & 3u ), float ( tile >> 2u ) ) * 0.25;\n"
	"\t\t\tfloat here = length ( away ) / place.w;\n"
	"\t\t\tfloat open = 0;\n"
	"\t\t\tfor ( int dy = -1; dy <= 1; dy++ ) {\n"
	"\t\t\t\tfor ( int dx = -1; dx <= 1; dx++ ) {\n"
	"\t\t\t\t\tfloat2 at = clamp ( tile_uv + float2 ( float ( dx ), float ( dy ) ) * edge.w, float2 ( edge.w ), float2 ( 1.0 - edge.w ) );\n"
	"\t\t\t\t\tfloat nearest = sample_level ( mesh_lamp_shadow, mesh_shadow_filter, corner + at * 0.25, 0 ).r;\n"
	"\t\t\t\t\topen += nearest < here - 0.004 ? 0.0 : 1.0;\n"
	"\t\t\t\t}\n"
	"\t\t\t}\n"
	"\t\t\tfade = fade * open / 9.0;\n"
	"\t\t}\n"
	"\t\tcolor += mesh_shade ( n, seen, l, base.rgb, metal, rough ) * tint.rgb * fade;\n"
	"\t}\n"
	"\tcolor += from.glow.rgb * sample ( mesh_glow, mesh_picture_filter, from.uv ).rgb;\n"
	"\treturn float4 ( color, base.a );\n"
	"}\n"
	"\n"
	"pixel float4 mesh_pixel ( mesh_to_pixel from ) {\n"
	"\treturn mesh_surface ( from );\n"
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
	"vertex line_to_pixel line_vertex ( line_point point ) {\n"
	"\tline_to_pixel out;\n"
	"\tout.position = line_camera.view_projection * float4 ( point.position, 1 );\n"
	"\tout.color = point.color;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 line_pixel ( line_to_pixel from ) {\n"
	"\treturn from.color;\n"
	"}";

constinit const char* const graphics::mesh_sky_source =
	"[pass] texture2d sky_panorama;\n"
	"[pass] sampler sky_panorama_filter;\n"
	"\n"
	"[draw] uniform sky_camera {\n"
	"\tfloat4 across;\n"
	"\tfloat4 upward;\n"
	"\tfloat4 ahead;\n"
	"\tfloat4 sun;\n"
	"\tfloat4 sun_color;\n"
	"\tfloat4 top;\n"
	"\tfloat4 horizon;\n"
	"\tfloat4 ground;\n"
	"}\n"
	"\n"
	"struct sky_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 at;\n"
	"}\n"
	"\n"
	"vertex sky_to_pixel sky_vertex ( uint corner : vertex_index ) {\n"
	"\tsky_to_pixel out;\n"
	"\tfloat2 at = float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) ) * 2.0 - 1.0;\n"
	"\tout.position = float4 ( at.x, at.y, 0, 1 );\n"
	"\tout.at = at;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 sky_pixel ( sky_to_pixel from ) {\n"
	"\tfloat3 look = normalize ( sky_camera.across.xyz * from.at.x + sky_camera.upward.xyz * from.at.y + sky_camera.ahead.xyz );\n"
	"\tfloat3 c = look.y >= 0 ? lerp ( sky_camera.horizon.rgb, sky_camera.top.rgb, sqrt ( look.y ) ) : lerp ( sky_camera.horizon.rgb, sky_camera.ground.rgb, sqrt ( -look.y ) );\n"
	"\tif ( sky_camera.ahead.w > 0 ) {\n"
	"\t\tfloat3 p = float3 ( look.x * sky_camera.across.w - look.z * sky_camera.upward.w, look.y, look.x * sky_camera.upward.w + look.z * sky_camera.across.w );\n"
	"\t\tfloat2 at = float2 ( atan2 ( p.x, -p.z ) * 0.15915494 + 0.5, acos ( clamp ( p.y, -1.0, 1.0 ) ) * 0.31830989 );\n"
	"\t\tc = sample_level ( sky_panorama, sky_panorama_filter, at, 0 ).rgb * sky_camera.ahead.w;\n"
	"\t}\n"
	"\tfloat facing = dot ( look, sky_camera.sun.xyz );\n"
	"\tfloat edge = sky_camera.sun.w;\n"
	"\tc += sky_camera.sun_color.rgb * ( smoothstep ( edge - ( 1.0 - edge ) * 0.15, edge, facing ) * sky_camera.sun_color.w + pow ( max ( facing, 0.0 ), 800.0 ) * 0.5 );\n"
	"\treturn float4 ( c, 1 );\n"
	"}";

constinit const char* const graphics::mesh_shadow_source =
	"struct shadow_point {\n"
	"\tfloat3 position;\n"
	"\tfloat3 normal;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 tangent;\n"
	"}\n"
	"\n"
	"struct shadow_instance {\n"
	"\tfloat4 across;\n"
	"\tfloat4 up;\n"
	"\tfloat4 forward;\n"
	"\tfloat4 place;\n"
	"\tfloat4 color;\n"
	"\tfloat4 surface;\n"
	"}\n"
	"\n"
	"[draw] uniform shadow_camera {\n"
	"\tfloat4x4 view_projection;\n"
	"\tfloat4 eye;\n"
	"}\n"
	"\n"
	"[material] texture2d shadow_picture;\n"
	"[material] sampler shadow_picture_filter;\n"
	"\n"
	"struct shadow_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat depth;\n"
	"\tfloat3 world;\n"
	"\tfloat2 uv;\n"
	"\tfloat cut;\n"
	"\tfloat alpha;\n"
	"}\n"
	"\n"
	"vertex shadow_to_pixel shadow_vertex ( shadow_point point, shadow_instance from ) {\n"
	"\tshadow_to_pixel out;\n"
	"\tfloat4 world = from.across * point.position.x + from.up * point.position.y + from.forward * point.position.z + from.place;\n"
	"\tout.position = shadow_camera.view_projection * world;\n"
	"\tout.depth = out.position.z / out.position.w;\n"
	"\tout.world = world.xyz;\n"
	"\tout.uv = point.uv;\n"
	"\tout.cut = from.surface.w;\n"
	"\tout.alpha = from.color.a;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 shadow_pixel ( shadow_to_pixel from ) {\n"
	"\tif ( from.cut > 0 ) {\n"
	"\t\tif ( sample ( shadow_picture, shadow_picture_filter, from.uv ).a * from.alpha < from.cut )\n"
	"\t\t\tdiscard;\n"
	"\t}\n"
	"\tif ( shadow_camera.eye.w > 0 )\n"
	"\t\treturn float4 ( length ( from.world - shadow_camera.eye.xyz ) * shadow_camera.eye.w, 0, 0, 1 );\n"
	"\treturn float4 ( from.depth, 0, 0, 1 );\n"
	"}";

bool graphics::meshes_shadows_begin ( mesh_drawer& drawer, gpu::device on ) {

	shade::result vertex_code;
	shade::result pixel_code;

	if ( !shaders_compile ( mesh_shadow_source, "shadow_vertex", vertex_code, drawer.problem ) || !shaders_compile ( mesh_shadow_source, "shadow_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::pipeline_desc desc;
	gpu::texture_desc color;
	gpu::texture_desc depth;
	gpu::sampler_desc filter;

	drawer.shadow_vertex = shaders_make ( on, vertex_code );
	drawer.shadow_pixel = shaders_make ( on, pixel_code );

	if ( !shaders_layouts ( on, stages, 2, drawer.shadow_layouts ) || !drawer.shadow_vertex.value || !drawer.shadow_pixel.value ) {

		drawer.problem = stock::text ( "the shadow shaders or layouts could not be made" );

		return false;

	}

	drawer.shadow_picture_binding = shaders_binding ( pixel_code.reflect, "shadow_picture" );
	drawer.shadow_picture_filter_binding = shaders_binding ( pixel_code.reflect, "shadow_picture_filter" );
	desc.vertex = drawer.shadow_vertex;
	desc.pixel = drawer.shadow_pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = drawer.shadow_layouts [ i ];

	desc.draw_data_size = MESH_SHADOW_DRAW_DATA;
	desc.streams [ 0 ].stride = SOLIDS_POINT_BYTES;
	desc.streams [ 1 ].stride = MESH_INSTANCE_BYTES;
	desc.streams [ 1 ].per_instance = true;
	desc.stream_count = 2;
	desc.attributes [ 0 ] = gpu::vertex_attribute { 0, 0, gpu::vertex_format::FLOAT3, 0 };
	desc.attributes [ 1 ] = gpu::vertex_attribute { 1, 0, gpu::vertex_format::FLOAT3, 12 };
	desc.attributes [ 2 ] = gpu::vertex_attribute { 2, 0, gpu::vertex_format::FLOAT2, 24 };
	desc.attributes [ 3 ] = gpu::vertex_attribute { 3, 0, gpu::vertex_format::FLOAT4, 32 };

	for ( int32_t i = 0; i < 6; i++ )
		desc.attributes [ 4 + i ] = gpu::vertex_attribute { 4 + i, 1, gpu::vertex_format::FLOAT4, i * 16 };

	desc.attribute_count = 10;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = gpu::format::R32_FLOAT;
	desc.color_count = 1;
	desc.depth = gpu::format::D32_FLOAT;
	desc.depth_test = true;
	desc.depth_write = true;
	desc.depth_compare = gpu::compare::GREATER_EQUAL;
	desc.name = "shadows";
	drawer.shadow_pipeline = gpu::pipeline_make ( on, desc );
	color.width = drawer.shadow_size;
	color.height = drawer.shadow_size;
	color.pixels = gpu::format::R32_FLOAT;
	color.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	color.name = "sun shadow";
	depth.width = drawer.shadow_size;
	depth.height = drawer.shadow_size;
	depth.pixels = gpu::format::D32_FLOAT;
	depth.uses = GPU_TEXTURE_DEPTH_TARGET;
	depth.name = "sun shadow depth";
	filter.larger = gpu::filter::NEAREST;
	filter.smaller = gpu::filter::NEAREST;
	filter.between_mips = gpu::filter::NEAREST;
	filter.u = gpu::address::CLAMP;
	filter.v = gpu::address::CLAMP;
	filter.w = gpu::address::CLAMP;
	filter.name = "sun shadow filter";
	drawer.shadow_color = gpu::texture_make ( on, color );
	drawer.shadow_depth = gpu::texture_make ( on, depth );
	drawer.shadow_filter = gpu::sampler_make ( on, filter );
	color.width = MESH_LAMP_SHADOW_SIZE;
	color.height = MESH_LAMP_SHADOW_SIZE;
	color.name = "lamp shadow";
	depth.width = MESH_LAMP_SHADOW_SIZE;
	depth.height = MESH_LAMP_SHADOW_SIZE;
	depth.name = "lamp shadow depth";
	drawer.lamp_shadow_color = gpu::texture_make ( on, color );
	drawer.lamp_shadow_depth = gpu::texture_make ( on, depth );

	if ( !drawer.shadow_pipeline.value || !drawer.shadow_color.value || !drawer.shadow_depth.value || !drawer.shadow_filter.value || !drawer.lamp_shadow_color.value || !drawer.lamp_shadow_depth.value ) {

		drawer.problem = stock::text ( "the shadow pipeline, target or filter could not be made" );

		return false;

	}

	if ( !skinning_shadows_begin ( drawer.skinned, drawer.shadow_pixel, drawer.shadow_layouts ) ) {

		drawer.problem = drawer.skinned.problem;

		return false;

	}

	return true;

}

float graphics::meshes_ring_reach ( const mesh_light& light, int32_t ring ) {

	float reach = light.shadow_reach;

	for ( int32_t c = light.rings - 1; c > ring; c-- )
		reach /= light.ring_step;

	return reach;

}

float graphics::meshes_ring_depth ( const mesh_light& light, int32_t ring ) {

	return stock::max ( MESH_SHADOW_DEPTH, meshes_ring_reach ( light, ring ) * 4.0f );

}

void graphics::meshes_shadow_matrix ( const mesh_light& light, int32_t ring, float* out ) {

	float reach = meshes_ring_reach ( light, ring );
	float depth = meshes_ring_depth ( light, ring );
	stock::vector3 toward = stock::normalize ( stock::vector3 { light.sun [ 0 ], light.sun [ 1 ], light.sun [ 2 ] } );
	stock::vector3 up = stock::abs ( toward.y ) > 0.95f ? stock::vector3 { 1.0f, 0.0f, 0.0f } : stock::vector3 { 0.0f, 1.0f, 0.0f };
	stock::vector3 from = toward * ( -depth * 0.5f );
	stock::matrix4 look = stock::look_at ( from, { 0.0f, 0.0f, 0.0f }, up );
	double texel = static_cast < double > ( reach ) * 2.0 / static_cast < double > ( MESH_RING_SIZE );
	double across = static_cast < double > ( look.columns [ 0 ].x ) * light.origin [ 0 ] + static_cast < double > ( look.columns [ 1 ].x ) * light.origin [ 1 ] + static_cast < double > ( look.columns [ 2 ].x ) * light.origin [ 2 ];
	double upward = static_cast < double > ( look.columns [ 0 ].y ) * light.origin [ 0 ] + static_cast < double > ( look.columns [ 1 ].y ) * light.origin [ 1 ] + static_cast < double > ( look.columns [ 2 ].y ) * light.origin [ 2 ];
	float slide_x = static_cast < float > ( across - stock::floor ( across / texel ) * texel );
	float slide_y = static_cast < float > ( upward - stock::floor ( upward / texel ) * texel );
	stock::matrix4 lens = stock::orthographic ( -reach - slide_x, reach - slide_x, -reach - slide_y, reach - slide_y, 0.0f, depth );
	stock::matrix4 both = lens * look;

	stock::bytes_copy ( out, &both, 64 );

}

void graphics::meshes_light_head ( const mesh_light& light, int32_t shadow_size, float* out ) {

	for ( int32_t i = 0; i < MESH_LIGHT_HEAD_BYTES / 4; i++ )
		out [ i ] = 0.0f;

	out [ MESH_LIGHT_SETUP * 4 + 3 ] = light.lamp_shadows_ready && light.lamp_tiles > 0 ? 1.0f : 0.0f;
	out [ MESH_LIGHT_OUTPUT * 4 ] = static_cast < float > ( light.output );
	out [ MESH_LIGHT_OUTPUT * 4 + 1 ] = light.output_scale;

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

	if ( !light.sun_shadows || !light.shadow_ready || shadow_size <= 0 )
		return;

	for ( int32_t c = 0; c < light.rings; c++ ) {

		float texel = meshes_ring_reach ( light, c ) * 2.0f / static_cast < float > ( MESH_RING_SIZE );
		float* knobs = out + ( MESH_LIGHT_RING_KNOBS + c ) * 4;

		for ( int32_t i = 0; i < 16; i++ )
			out [ c * 16 + i ] = light.shadow_matrices [ c ] [ i ];

		knobs [ 0 ] = texel * MESH_SHADOW_NUDGE_TEXELS;
		knobs [ 1 ] = texel * MESH_SHADOW_BIAS_TEXELS / meshes_ring_depth ( light, c );
		knobs [ 2 ] = MESH_RING_MARGIN_TEXELS / static_cast < float > ( MESH_RING_SIZE );
		knobs [ 3 ] = 1.0f / static_cast < float > ( MESH_RING_SIZE );

	}

	out [ MESH_LIGHT_SETUP * 4 ] = 1.0f;
	out [ MESH_LIGHT_SETUP * 4 + 1 ] = static_cast < float > ( light.rings );
	out [ MESH_LIGHT_SETUP * 4 + 2 ] = 1.0f / stock::max ( light.ring_blend, 0.0001f );

}

int32_t graphics::meshes_instances_write ( mesh_drawer& drawer, const mesh_item* items, int32_t count, bool casters_only, int32_t* firsts, int32_t* counts, int64_t& offset ) {

	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( count ) * MESH_INSTANCE_BYTES, offset );
	int32_t written = 0;

	if ( !into )
		return -1;

	for ( int32_t shape = 0; shape < SOLIDS_COUNT; shape++ ) {

		firsts [ shape ] = written;

		for ( int32_t i = 0; i < count; i++ ) {

			if ( static_cast < int32_t > ( items [ i ].shape ) != shape || ( casters_only && !items [ i ].casts ) || !items [ i ].file.empty ( ) || !items [ i ].picture.empty ( ) || items [ i ].blend != MESH_BLEND_OPAQUE )
				continue;

			float surface [ 4 ] = { items [ i ].metal, items [ i ].rough, 0.0f, 0.0f };
			float glow [ 4 ] = { items [ i ].glow [ 0 ], items [ i ].glow [ 1 ], items [ i ].glow [ 2 ], 0.0f };

			stock::bytes_copy ( into + static_cast < int64_t > ( written ) * MESH_INSTANCE_BYTES, items [ i ].model, 64 );
			stock::bytes_copy ( into + static_cast < int64_t > ( written ) * MESH_INSTANCE_BYTES + 64, items [ i ].color, 16 );
			stock::bytes_copy ( into + static_cast < int64_t > ( written ) * MESH_INSTANCE_BYTES + 80, surface, 16 );
			stock::bytes_copy ( into + static_cast < int64_t > ( written ) * MESH_INSTANCE_BYTES + 96, glow, 16 );
			written++;

		}

		counts [ shape ] = written - firsts [ shape ];

	}

	return written;

}

bool graphics::meshes_draw_ranges ( mesh_drawer& drawer, gpu::commands list, int32_t level, const int32_t* firsts, const int32_t* counts ) {

	bool fine = true;

	for ( int32_t shape = 0; fine && shape < SOLIDS_COUNT; shape++ ) {

		const solid_range& range = drawer.solids.ranges [ level ] [ shape ];

		if ( counts [ shape ] == 0 )
			continue;

		fine = gpu::draw_indexed ( list, range.index_count, counts [ shape ], range.first_index, 0, firsts [ shape ] );
		drawer.draws++;

	}

	return fine;

}

bool graphics::meshes_draw_solids ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, bool casters_only ) {

	int32_t firsts [ SOLIDS_COUNT ] = { };
	int32_t counts [ SOLIDS_COUNT ] = { };
	int64_t offset = 0;

	if ( count <= 0 )
		return true;

	return meshes_instances_write ( drawer, items, count, casters_only, firsts, counts, offset ) >= 0 && gpu::vertices_set ( list, 1, drawer.instances.buffer, offset ) && meshes_draw_ranges ( drawer, list, 0, firsts, counts );

}

bool graphics::meshes_draw_batch ( mesh_drawer& drawer, gpu::commands list, const float* matrix, const float* eye, float pixels_high, const double* origin, const solid_batch& standing ) {

	solid_cut cut;
	int64_t offset = 0;

	batches_cut ( matrix, eye, pixels_high, cut );
	batches_pick ( standing, origin, cut, drawer.picks );

	if ( drawer.picks.total == 0 )
		return true;

	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( drawer.picks.total ) * MESH_INSTANCE_BYTES, offset );

	if ( !into )
		return false;

	batches_write ( standing, origin, drawer.picks, into );

	bool fine = gpu::vertices_set ( list, 1, drawer.instances.buffer, offset );
	int32_t written = 0;

	for ( int32_t level = 0; fine && level < SOLIDS_LEVELS; level++ ) {

		int32_t firsts [ SOLIDS_COUNT ] = { };
		int32_t counts [ SOLIDS_COUNT ] = { };

		for ( int32_t shape = 0; shape < SOLIDS_COUNT; shape++ ) {

			firsts [ shape ] = written;
			counts [ shape ] = drawer.picks.found [ level ] [ shape ].count ( );
			written += counts [ shape ];

		}

		fine = meshes_draw_ranges ( drawer, list, level, firsts, counts );

	}

	return fine;

}

bool graphics::meshes_shadow_pass ( mesh_drawer& drawer, gpu::commands list, mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	tools::mark_scope marked ( "sun shadow", tools::mark_group::PASS );

	light.shadow_ready = false;

	if ( !light.sun_shadows || ( count <= 0 && !standing ) || !drawer.shadow_pipeline.value )
		return true;

	gpu::pass_desc pass;

	for ( int32_t c = 0; c < light.rings; c++ )
		meshes_shadow_matrix ( light, c, light.shadow_matrices [ c ] );

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, drawer.shadow_color );
	pass.color_count = 1;
	pass.depth.target = gpu::texture_view ( drawer.on, drawer.shadow_depth );
	pass.depth.clear.depth = 0.0f;
	pass.width = drawer.shadow_size;
	pass.height = drawer.shadow_size;
	pass.name = "sun shadow";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	bool fine = true;

	for ( int32_t c = 0; fine && c < light.rings; c++ ) {

		int32_t left = ( c & 1 ) * MESH_RING_SIZE;
		int32_t top = ( c >> 1 ) * MESH_RING_SIZE;

		gpu::viewport_set ( list, static_cast < float > ( left ), static_cast < float > ( top ), static_cast < float > ( MESH_RING_SIZE ), static_cast < float > ( MESH_RING_SIZE ) );
		gpu::scissor_set ( list, left, top, MESH_RING_SIZE, MESH_RING_SIZE );
		fine = meshes_shadow_casters ( drawer, list, light.shadow_matrices [ c ], nullptr, static_cast < float > ( MESH_RING_SIZE ), light.origin, standing, items, count );

	}

	gpu::pass_end ( list );
	light.shadow_ready = fine;

	return fine;

}

bool graphics::meshes_shadow_casters ( mesh_drawer& drawer, gpu::commands list, const float* matrix, const float* eye, float pixels_high, const double* origin, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	float data [ MESH_SHADOW_DRAW_DATA / 4 ] = { };
	gpu::bind_set plain = meshes_shadow_material ( drawer, drawer.white );

	stock::bytes_copy ( data, matrix, 64 );

	if ( eye )
		stock::bytes_copy ( data + 16, eye, 16 );

	bool fine = plain.value && gpu::pipeline_set ( list, drawer.shadow_pipeline ) && gpu::draw_data ( list, data, MESH_SHADOW_DRAW_DATA ) && gpu::bind_set_use ( list, 2, plain ) && gpu::vertices_set ( list, 0, drawer.points, 0 ) && gpu::indices_set ( list, drawer.indices, 0, true );

	fine = fine && meshes_draw_solids ( drawer, list, items, count, true );

	if ( fine && standing )
		fine = meshes_draw_batch ( drawer, list, matrix, data + 16, pixels_high, origin, *standing );

	return fine && meshes_draw_files ( drawer, list, items, count, true ) && meshes_draw_pictures ( drawer, list, items, count, true ) && reliefs_shadow ( drawer, list, data, items, count ) && meshes_draw_skinned ( drawer, list, data, MESH_SHADOW_DRAW_DATA, gpu::bind_set ( ), items, count, true );

}

int32_t graphics::meshes_picture_file ( mesh_drawer& drawer, const stock::text& path ) {

	for ( int32_t i = 0; i < drawer.picture_files.count ( ); i++ )
		if ( drawer.picture_files [ i ].path == path )
			return drawer.picture_files [ i ].failed ? -1 : i;

	if ( path.empty ( ) || drawer.picture_files.count ( ) >= MESH_PICTURE_FILES_MOST )
		return -1;

	mesh_picture_slot made;

	made.path = path;
	drawer.picture_files.push ( stock::move ( made ) );

	return drawer.picture_files.count ( ) - 1;

}

gpu::texture graphics::meshes_picture_found ( const mesh_drawer& drawer, const stock::text& path ) {

	for ( const mesh_picture_slot& one : drawer.picture_files )
		if ( one.path == path )
			return one.uploaded ? one.texture : gpu::texture ( );

	return gpu::texture ( );

}

bool graphics::meshes_pictures_upload ( mesh_drawer& drawer, gpu::commands list ) {

	for ( mesh_picture_slot& one : drawer.picture_files ) {

		if ( one.failed || one.uploaded )
			continue;

		tools::mark_scope loading ( tools::marks_text ( one.path ), tools::mark_group::LOAD );
		slice_spec sliced;

		if ( slices_spec ( one.path, sliced ) ) {

			image::picture cut;

			one.texture = slices_make ( drawer.content_root, sliced, cut, one.problem ) ? meshes_picture_plain ( drawer, list, cut ) : gpu::texture ( );
			one.uploaded = one.texture.value != 0;
			one.failed = !one.uploaded;

			continue;

		}

		bool rooted = one.path.find ( ":" ) >= 0 || one.path.starts ( "/" ) || drawer.content_root.empty ( );
		stock::text full = rooted ? one.path : stock::path_join ( drawer.content_root, one.path );
		models::model_image read;

		if ( os::file_load ( full, read.bytes ) != os::file_error::NONE ) {

			one.failed = true;
			one.problem = stock::text ( stock::writer ( ).add ( "the picture " ).add ( one.path ).add ( " cannot be read" ).get ( ) );

			continue;

		}

		one.texture = meshes_picture ( drawer, list, read );
		one.uploaded = one.texture.value != 0;
		one.failed = !one.uploaded;

		if ( one.failed )
			one.problem = stock::text ( stock::writer ( ).add ( "the picture " ).add ( one.path ).add ( " is not a picture Lathe reads" ).get ( ) );

	}

	return true;

}

gpu::bind_set graphics::meshes_shadow_material ( mesh_drawer& drawer, gpu::texture picture ) {

	for ( const mesh_shadow_set& one : drawer.shadow_sets )
		if ( one.texture == picture.value )
			return one.set;

	if ( drawer.shadow_sets.count ( ) >= MESH_SHADOW_SETS_MOST ) {

		for ( const mesh_shadow_set& one : drawer.shadow_sets )
			gpu::bind_set_destroy ( drawer.on, one.set );

		drawer.shadow_sets.clear ( );

	}

	gpu::bind_item items [ 2 ];
	mesh_shadow_set made;

	items [ 0 ].slot = drawer.shadow_picture_binding;
	items [ 0 ].picture = gpu::texture_view ( drawer.on, picture );
	items [ 1 ].slot = drawer.shadow_picture_filter_binding;
	items [ 1 ].filter = drawer.picture_filter;
	made.texture = picture.value;
	made.set = gpu::bind_set_make ( drawer.on, drawer.shadow_layouts [ 2 ], items, 2 );

	if ( made.set.value )
		drawer.shadow_sets.push ( made );

	return made.set;

}

bool graphics::meshes_draw_pictures ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, bool casters_only ) {

	int32_t wanted = 0;

	for ( int32_t i = 0; i < count; i++ )
		if ( !items [ i ].picture.empty ( ) && items [ i ].blend == MESH_BLEND_OPAQUE && ( !casters_only || items [ i ].casts ) && meshes_picture_found ( drawer, items [ i ].picture ).value )
			wanted++;

	if ( wanted == 0 )
		return true;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( wanted ) * MESH_INSTANCE_BYTES, offset );
	const solid_range& card = drawer.solids.ranges [ 0 ] [ static_cast < int32_t > ( solid::CARD ) ];
	int32_t written = 0;
	bool fine = into != nullptr && gpu::vertices_set ( list, 0, drawer.points, 0 ) && gpu::vertices_set ( list, 1, drawer.instances.buffer, offset ) && gpu::indices_set ( list, drawer.indices, 0, true );

	for ( int32_t i = 0; fine && i < count; i++ ) {

		const mesh_item& one = items [ i ];

		if ( one.picture.empty ( ) || one.blend != MESH_BLEND_OPAQUE || ( casters_only ? !one.casts || reliefs_deep ( drawer, one ) : reliefs_item ( one ) ) )
			continue;

		gpu::texture picture = meshes_picture_found ( drawer, one.picture );

		if ( !picture.value )
			continue;

		if ( casters_only ) {

			gpu::bind_set cut = meshes_shadow_material ( drawer, picture );

			fine = cut.value && gpu::bind_set_use ( list, 2, cut );

		} else {

			const gpu::texture pictures [ MESH_MATERIAL_PICTURES ] = { picture, drawer.flat, drawer.white, drawer.white, drawer.white };
			gpu::bind_set look = meshes_material_set ( drawer, pictures );

			fine = look.value && gpu::bind_set_use ( list, 2, look );

		}

		if ( !fine )
			break;

		float surface [ 4 ] = { one.metal, one.rough, 1.0f, one.cutout };
		float glow [ 4 ] = { one.glow [ 0 ], one.glow [ 1 ], one.glow [ 2 ], 0.0f };

		stock::bytes_copy ( into + static_cast < int64_t > ( written ) * MESH_INSTANCE_BYTES, one.model, 64 );
		stock::bytes_copy ( into + static_cast < int64_t > ( written ) * MESH_INSTANCE_BYTES + 64, one.color, 16 );
		stock::bytes_copy ( into + static_cast < int64_t > ( written ) * MESH_INSTANCE_BYTES + 80, surface, 16 );
		stock::bytes_copy ( into + static_cast < int64_t > ( written ) * MESH_INSTANCE_BYTES + 96, glow, 16 );
		fine = gpu::draw_indexed ( list, card.index_count, 1, card.first_index, 0, written );
		written++;
		drawer.draws++;

	}

	return fine;

}

void graphics::meshes_lamp_tiles ( mesh_light& light ) {

	light.lamp_tiles = 0;

	for ( int32_t i = 0; i < light.lamp_count && i < MESH_LAMPS_MOST; i++ ) {

		mesh_lamp& lamp = light.lamps [ i ];
		int32_t needed = lamp.spot ? 1 : 6;

		lamp.shadow_first = -1;
		lamp.shadow_tiles = 0;

		if ( !lamp.shadows || !( lamp.range > MESH_LAMP_NEAR ) || light.lamp_tiles + needed > MESH_LAMP_TILES )
			continue;

		lamp.shadow_first = light.lamp_tiles;
		lamp.shadow_tiles = needed;

		for ( int32_t face = 0; face < needed; face++ )
			meshes_lamp_matrix ( lamp, lamp.spot ? -1 : face, light.lamp_matrices [ light.lamp_tiles + face ] );

		light.lamp_tiles += needed;

	}

}

void graphics::meshes_lamp_matrix ( const mesh_lamp& lamp, int32_t face, float* out ) {

	const stock::vector3 faces [ 6 ] = { { 1.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, -1.0f } };
	stock::vector3 from = { lamp.position [ 0 ], lamp.position [ 1 ], lamp.position [ 2 ] };
	stock::vector3 toward = face >= 0 && face < 6 ? faces [ face ] : stock::normalize ( stock::vector3 { lamp.toward [ 0 ], lamp.toward [ 1 ], lamp.toward [ 2 ] } );
	stock::vector3 up = stock::abs ( toward.y ) > 0.95f ? stock::vector3 { 0.0f, 0.0f, 1.0f } : stock::vector3 { 0.0f, 1.0f, 0.0f };
	float field = MESH_LAMP_FACE_FIELD;

	if ( face < 0 )
		field = stock::clamp ( stock::acos ( stock::clamp ( lamp.outer, -1.0f, 1.0f ) ) * 2.0f * MESH_LAMP_SPOT_SPARE, 0.05f, 2.9f );

	stock::matrix4 look = stock::look_at ( from, from + toward, up );
	stock::matrix4 lens = stock::perspective ( field, 1.0f, MESH_LAMP_NEAR, stock::max ( lamp.range, MESH_LAMP_NEAR * 2.0f ) );
	stock::matrix4 both = lens * look;

	stock::bytes_copy ( out, &both, 64 );

}

bool graphics::meshes_lamp_shadow_pass ( mesh_drawer& drawer, gpu::commands list, mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	tools::mark_scope marked ( "lamp shadows", tools::mark_group::PASS );

	light.lamp_shadows_ready = false;
	meshes_lamp_tiles ( light );

	if ( light.lamp_tiles == 0 || ( count <= 0 && !standing ) || !drawer.shadow_pipeline.value || !drawer.lamp_shadow_color.value )
		return true;

	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, drawer.lamp_shadow_color );
	pass.colors [ 0 ].clear.real [ 0 ] = MESH_LAMP_FAR_CLEAR;
	pass.color_count = 1;
	pass.depth.target = gpu::texture_view ( drawer.on, drawer.lamp_shadow_depth );
	pass.depth.clear.depth = 0.0f;
	pass.width = MESH_LAMP_SHADOW_SIZE;
	pass.height = MESH_LAMP_SHADOW_SIZE;
	pass.name = "lamp shadows";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	bool fine = true;

	for ( int32_t i = 0; fine && i < light.lamp_count; i++ ) {

		const mesh_lamp& lamp = light.lamps [ i ];
		float eye [ 4 ] = { lamp.position [ 0 ], lamp.position [ 1 ], lamp.position [ 2 ], 1.0f / stock::max ( lamp.range, MESH_LAMP_NEAR ) };

		for ( int32_t t = 0; fine && t < lamp.shadow_tiles; t++ ) {

			int32_t tile = lamp.shadow_first + t;
			int32_t left = ( tile % MESH_LAMP_TILES_ACROSS ) * MESH_LAMP_TILE_SIZE;
			int32_t top = ( tile / MESH_LAMP_TILES_ACROSS ) * MESH_LAMP_TILE_SIZE;

			gpu::viewport_set ( list, static_cast < float > ( left ), static_cast < float > ( top ), static_cast < float > ( MESH_LAMP_TILE_SIZE ), static_cast < float > ( MESH_LAMP_TILE_SIZE ) );
			gpu::scissor_set ( list, left, top, MESH_LAMP_TILE_SIZE, MESH_LAMP_TILE_SIZE );
			fine = meshes_shadow_casters ( drawer, list, light.lamp_matrices [ tile ], eye, static_cast < float > ( MESH_LAMP_TILE_SIZE ), light.origin, standing, items, count );

		}

	}

	gpu::pass_end ( list );
	light.lamp_shadows_ready = fine;

	return fine;

}

int32_t graphics::meshes_file ( mesh_drawer& drawer, const stock::text& path ) {

	for ( int32_t i = 0; i < drawer.files.count ( ); i++ )
		if ( drawer.files [ i ].path == path )
			return drawer.files [ i ].failed ? -1 : i;

	if ( path.empty ( ) || drawer.files.count ( ) >= MESH_FILES_MOST )
		return -1;

	mesh_model_slot made;

	made.path = path;
	meshes_file_fill ( drawer, made );
	drawer.files.push ( stock::move ( made ) );

	return drawer.files.back ( ).failed ? -1 : drawer.files.count ( ) - 1;

}

void graphics::meshes_file_fill ( mesh_drawer& drawer, mesh_model_slot& made ) {

	bool rooted = made.path.find ( ":" ) >= 0 || made.path.starts ( "/" ) || drawer.content_root.empty ( );
	stock::text full = rooted ? made.path : stock::path_join ( drawer.content_root, made.path );

	made.failed = !models::model_load ( full, made.data, made.problem );

	if ( !made.failed ) {

		gpu::buffer_desc points;
		gpu::buffer_desc indices;

		points.size = static_cast < int64_t > ( made.data.vertices.count ( ) ) * SOLIDS_POINT_BYTES;
		points.uses = GPU_BUFFER_VERTEX | GPU_BUFFER_COPY_TARGET;
		points.name = "model points";
		indices.size = static_cast < int64_t > ( made.data.indices.count ( ) ) * 4;
		indices.uses = GPU_BUFFER_INDEX | GPU_BUFFER_COPY_TARGET;
		indices.name = "model indices";
		made.points = gpu::buffer_make ( drawer.on, points );
		made.indices = gpu::buffer_make ( drawer.on, indices );
		made.parts = made.data.parts;
		made.nodes = made.data.nodes;
		made.clips = made.data.clips;
		made.skins = made.data.skins;
		models::model_weight_firsts ( made.nodes, made.weight_firsts );
		skinning_file_fill ( drawer.skinned, made.skinning, made.data );
		made.failed = !made.points.value || !made.indices.value || ( !made.data.binds.empty ( ) && !made.data.skins.empty ( ) && !made.skinning.skinned );

	}

}

int32_t graphics::meshes_reload ( mesh_drawer& drawer, const stock::text& path ) {

	stock::text wanted = stock::path_normalize ( path );
	int32_t done = 0;

	for ( mesh_model_slot& one : drawer.files ) {

		bool rooted = one.path.find ( ":" ) >= 0 || one.path.starts ( "/" ) || drawer.content_root.empty ( );

		if ( !( stock::path_normalize ( rooted ? one.path : stock::path_join ( drawer.content_root, one.path ) ) == wanted ) )
			continue;

		if ( one.points.value )
			gpu::buffer_destroy ( drawer.on, one.points );

		if ( one.indices.value )
			gpu::buffer_destroy ( drawer.on, one.indices );

		skinning_file_drop ( drawer.skinned, one.skinning );

		for ( gpu::texture& picture : one.pictures )
			if ( picture.value )
				gpu::texture_destroy ( drawer.on, picture );

		mesh_model_slot fresh;

		fresh.path = one.path;
		fresh.used = one.used;
		one = stock::move ( fresh );
		meshes_file_fill ( drawer, one );
		done++;

	}

	for ( mesh_picture_slot& one : drawer.picture_files ) {

		bool rooted = one.path.find ( ":" ) >= 0 || one.path.starts ( "/" ) || drawer.content_root.empty ( );

		if ( !( stock::path_normalize ( rooted ? one.path : stock::path_join ( drawer.content_root, one.path ) ) == wanted ) )
			continue;

		if ( one.texture.value )
			gpu::texture_destroy ( drawer.on, one.texture );

		one.texture = gpu::texture ( );
		one.failed = false;
		one.uploaded = false;
		one.problem = stock::text ( );
		done++;

	}

	return done;

}

int32_t graphics::meshes_file_find ( const mesh_drawer& drawer, const stock::text& path ) {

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

		for ( const models::model_image& image : one.data.images )
			one.pictures.push ( meshes_picture ( drawer, list, image ) );

		one.uploaded = gpu::upload_to_buffer ( list, one.points, 0, points.data ( ), static_cast < int64_t > ( points.count ( ) ) * 4 ) && gpu::upload_to_buffer ( list, one.indices, 0, one.data.indices.data ( ), static_cast < int64_t > ( one.data.indices.count ( ) ) * 4 ) && skinning_file_upload ( drawer.skinned, one.skinning, list, one.data, points );
		one.failed = !one.uploaded;
		one.data = models::model ( );
		fine = fine && one.uploaded;

	}

	return fine;

}

bool graphics::meshes_draw_files ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, bool casters_only ) {

	int32_t wanted = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t slot = items [ i ].file.empty ( ) || ( casters_only && !items [ i ].casts ) ? -1 : meshes_file_find ( drawer, items [ i ].file );

		if ( slot >= 0 )
			wanted += drawer.files [ slot ].parts.count ( );

	}

	if ( wanted == 0 )
		return true;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( wanted ) * MESH_INSTANCE_BYTES, offset );
	int32_t written = 0;
	bool fine = into != nullptr && gpu::vertices_set ( list, 1, drawer.instances.buffer, offset );

	for ( int32_t i = 0; fine && i < count; i++ ) {

		int32_t slot = items [ i ].file.empty ( ) || ( casters_only && !items [ i ].casts ) ? -1 : meshes_file_find ( drawer, items [ i ].file );

		if ( slot < 0 )
			continue;

		const mesh_model_slot& file = drawer.files [ slot ];
		stock::list < stock::matrix4 > deltas;
		gpu::buffer points = file.points;
		int64_t points_at = 0;

		meshes_file_pose ( file, items [ i ], deltas );

		if ( !meshes_item_points ( drawer, slot, items [ i ], false, points, points_at ) ) {

			points = file.points;
			points_at = 0;

		}

		fine = gpu::vertices_set ( list, 0, points, points_at ) && gpu::indices_set ( list, file.indices, 0, true );

		for ( int32_t p = 0; fine && p < file.parts.count ( ); p++ ) {

			const models::model_part& part = file.parts [ p ];
			float color [ 4 ] = { };
			float placed [ 16 ] = { };

			if ( part.skin >= 0 && file.skinning.skinned )
				continue;

			stock::bytes_copy ( placed, items [ i ].model, 64 );

			if ( part.skin < 0 && part.node >= 0 && part.node < deltas.count ( ) ) {

				stock::matrix4 whole;

				stock::bytes_copy ( &whole, items [ i ].model, 64 );
				whole = whole * deltas [ part.node ];
				stock::bytes_copy ( placed, &whole, 64 );

			}

			for ( int32_t c = 0; c < 4; c++ )
				color [ c ] = items [ i ].color [ c ] * part.color [ c ];

			if ( !casters_only ) {

				const gpu::texture pictures [ MESH_MATERIAL_PICTURES ] = {
					meshes_file_picture ( file, part.image, drawer.white ),
					meshes_file_picture ( file, part.bumps, drawer.flat ),
					meshes_file_picture ( file, part.finish, drawer.white ),
					meshes_file_picture ( file, part.glow_image, drawer.white ),
					meshes_file_picture ( file, part.shade_image, drawer.white )
				};
				gpu::bind_set look = meshes_material_set ( drawer, pictures );

				fine = look.value && gpu::bind_set_use ( list, 2, look );

				if ( !fine )
					break;

			} else {

				gpu::bind_set cut = meshes_shadow_material ( drawer, part.cutout > 0.0f ? meshes_file_picture ( file, part.image, drawer.white ) : drawer.white );

				fine = cut.value && gpu::bind_set_use ( list, 2, cut );

				if ( !fine )
					break;

			}

			float surface [ 4 ] = { part.metal, part.rough, part.bumps >= 0 ? part.bump_scale : 1.0f, part.cutout };
			float glow [ 4 ] = { part.glow [ 0 ], part.glow [ 1 ], part.glow [ 2 ], part.shade_image >= 0 ? part.shade_strength : 0.0f };

			stock::bytes_copy ( into + static_cast < int64_t > ( written ) * MESH_INSTANCE_BYTES, placed, 64 );
			stock::bytes_copy ( into + static_cast < int64_t > ( written ) * MESH_INSTANCE_BYTES + 64, color, 16 );
			stock::bytes_copy ( into + static_cast < int64_t > ( written ) * MESH_INSTANCE_BYTES + 80, surface, 16 );
			stock::bytes_copy ( into + static_cast < int64_t > ( written ) * MESH_INSTANCE_BYTES + 96, glow, 16 );
			fine = gpu::draw_indexed ( list, part.index_count, 1, part.first_index, 0, written );
			written++;
			drawer.draws++;

		}

	}

	return fine;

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
	drawer.lines = gpu::pipeline_make ( on, desc );

	if ( !drawer.lines.value ) {

		drawer.problem = stock::text ( "the line pipeline could not be made" );

		return false;

	}

	return true;

}

bool graphics::meshes_draw_lines ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const mesh_line* lines, int32_t count ) {

	if ( count <= 0 || !drawer.lines.value )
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

	return gpu::pipeline_set ( list, drawer.lines ) && gpu::draw_data ( list, view_projection, 64 ) && gpu::vertices_set ( list, 0, drawer.instances.buffer, offset ) && gpu::draw ( list, count * 2 );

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

	for ( int32_t a = 0; a < 4; a++ )
		out [ 8 + a ] = vertex.tangent [ a ];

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
		if ( item.clip.empty ( ) || file.clips [ c ].name == item.clip )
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

	for ( const models::model_node& one : file.nodes )
		total += one.weights.count ( );

	if ( !item.weights.empty ( ) && item.weights.count ( ) == total ) {

		out = item.weights;

		return;

	}

	const models::model_clip* clip = meshes_file_clip ( file, item, time );

	models::model_weights ( file.nodes, clip, time, out );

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

bool graphics::meshes_item_points ( mesh_drawer& drawer, int32_t slot, const mesh_item& item, bool bound, gpu::buffer& buffer, int64_t& offset ) {

	const mesh_model_slot& file = drawer.files [ slot ];

	buffer = bound ? file.skinning.bound : file.points;
	offset = 0;

	if ( file.skinning.morphs.empty ( ) )
		return true;

	stock::list < float > weights;

	meshes_file_weights ( file, item, weights );

	if ( !skinning_weighted ( file.skinning, weights, file.weight_firsts ) )
		return true;

	uint64_t key = skinning_hash ( meshes_pose_key ( item ), weights.data ( ), static_cast < int64_t > ( weights.count ( ) ) * 4 );

	return skinning_points ( drawer.skinned, slot, key, file.skinning, weights, file.weight_firsts, bound, buffer, offset );

}

bool graphics::meshes_draw_skinned ( mesh_drawer& drawer, gpu::commands list, const float* constants, int32_t constants_size, gpu::bind_set lamps, const mesh_item* items, int32_t count, bool casters_only ) {

	int32_t wanted = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t slot = items [ i ].file.empty ( ) || ( casters_only && !items [ i ].casts ) ? -1 : meshes_file_find ( drawer, items [ i ].file );

		if ( slot < 0 || !drawer.files [ slot ].skinning.skinned )
			continue;

		for ( const models::model_part& part : drawer.files [ slot ].parts )
			if ( part.skin >= 0 )
				wanted++;

	}

	gpu::pipeline pipeline = casters_only ? drawer.skinned.shadow : drawer.skinned.mesh;

	if ( wanted == 0 || !pipeline.value )
		return true;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( wanted ) * SKINNING_INSTANCE_BYTES, offset );
	gpu::buffer instances = drawer.instances.buffer;
	int32_t written = 0;
	bool fine = into != nullptr && gpu::pipeline_set ( list, pipeline ) && gpu::draw_data ( list, constants, constants_size ) && ( casters_only || gpu::bind_set_use ( list, 1, lamps ) );
	uint32_t joint_set = 0;

	for ( int32_t i = 0; fine && i < count; i++ ) {

		int32_t slot = items [ i ].file.empty ( ) || ( casters_only && !items [ i ].casts ) ? -1 : meshes_file_find ( drawer, items [ i ].file );

		if ( slot < 0 || !drawer.files [ slot ].skinning.skinned )
			continue;

		const mesh_model_slot& file = drawer.files [ slot ];
		stock::list < stock::matrix4 > deltas;
		gpu::buffer points;
		int64_t points_at = 0;

		meshes_file_pose ( file, items [ i ], deltas );

		int32_t first = skinning_rows ( drawer.skinned, slot, meshes_pose_key ( items [ i ] ), file.skinning, file.skins, file.nodes, deltas );
		gpu::bind_set joints = skinning_set ( drawer.skinned );

		if ( first < 0 || !joints.value || !meshes_item_points ( drawer, slot, items [ i ], true, points, points_at ) )
			continue;

		if ( joints.value != joint_set ) {

			fine = gpu::bind_set_use ( list, 3, joints );
			joint_set = joints.value;

		}

		fine = fine && gpu::vertices_set ( list, 0, points, points_at ) && gpu::vertices_set ( list, 1, file.skinning.bones, 0 ) && gpu::vertices_set ( list, 2, instances, offset ) && gpu::indices_set ( list, file.indices, 0, true );

		for ( int32_t p = 0; fine && p < file.parts.count ( ); p++ ) {

			const models::model_part& part = file.parts [ p ];
			float color [ 4 ] = { };

			if ( part.skin < 0 )
				continue;

			for ( int32_t c = 0; c < 4; c++ )
				color [ c ] = items [ i ].color [ c ] * part.color [ c ];

			if ( !casters_only ) {

				const gpu::texture pictures [ MESH_MATERIAL_PICTURES ] = {
					meshes_file_picture ( file, part.image, drawer.white ),
					meshes_file_picture ( file, part.bumps, drawer.flat ),
					meshes_file_picture ( file, part.finish, drawer.white ),
					meshes_file_picture ( file, part.glow_image, drawer.white ),
					meshes_file_picture ( file, part.shade_image, drawer.white )
				};
				gpu::bind_set look = meshes_material_set ( drawer, pictures );

				fine = look.value && gpu::bind_set_use ( list, 2, look );

			} else {

				gpu::bind_set cut = meshes_shadow_material ( drawer, part.cutout > 0.0f ? meshes_file_picture ( file, part.image, drawer.white ) : drawer.white );

				fine = cut.value && gpu::bind_set_use ( list, 2, cut );

			}

			if ( !fine )
				break;

			float surface [ 4 ] = { part.metal, part.rough, part.bumps >= 0 ? part.bump_scale : 1.0f, part.cutout };
			float glow [ 4 ] = { part.glow [ 0 ], part.glow [ 1 ], part.glow [ 2 ], part.shade_image >= 0 ? part.shade_strength : 0.0f };

			skinning_instance ( items [ i ].model, color, surface, glow, first, into + static_cast < int64_t > ( written ) * SKINNING_INSTANCE_BYTES );
			fine = gpu::draw_indexed ( list, part.index_count, 1, part.first_index, 0, written );
			written++;
			drawer.draws++;

		}

	}

	return fine;

}

gpu::bind_set graphics::meshes_material_set ( mesh_drawer& drawer, const gpu::texture* pictures ) {

	for ( const mesh_material_set& one : drawer.materials ) {

		bool same = true;

		for ( int32_t p = 0; p < MESH_MATERIAL_PICTURES; p++ )
			same = same && one.pictures [ p ] == pictures [ p ].value;

		if ( same )
			return one.set;

	}

	gpu::bind_item items [ MESH_MATERIAL_PICTURES + 1 ];
	mesh_material_set made;

	for ( int32_t p = 0; p < MESH_MATERIAL_PICTURES; p++ ) {

		items [ p ].slot = drawer.material_bindings [ p ];
		items [ p ].picture = gpu::texture_view ( drawer.on, pictures [ p ] );
		made.pictures [ p ] = pictures [ p ].value;

	}

	items [ MESH_MATERIAL_PICTURES ].slot = drawer.picture_filter_binding;
	items [ MESH_MATERIAL_PICTURES ].filter = drawer.picture_filter;
	made.set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 2 ], items, MESH_MATERIAL_PICTURES + 1 );

	if ( made.set.value )
		drawer.materials.push ( made );

	return made.set;

}

gpu::texture graphics::meshes_picture ( mesh_drawer& drawer, gpu::commands list, const models::model_image& image ) {

	image::picture read;
	image::picture plain;
	gpu::texture made;

	if ( image.bytes.empty ( ) )
		return made;

	bool fine = image::png_read ( image.bytes.data ( ), image.bytes.count ( ), read ) == image::status::OK || image::jpeg_read ( image.bytes.data ( ), image.bytes.count ( ), read ) == image::status::OK || image::tga_read ( image.bytes.data ( ), image.bytes.count ( ), read ) == image::status::OK || image::bmp_read ( image.bytes.data ( ), image.bytes.count ( ), read ) == image::status::OK;

	if ( !fine || read.empty ( ) || !image::convert ( read, image::layout::RGBA8, plain ) )
		return made;

	return meshes_picture_plain ( drawer, list, plain );

}

gpu::texture graphics::meshes_picture_plain ( mesh_drawer& drawer, gpu::commands list, const image::picture& plain ) {

	gpu::texture made;

	if ( plain.empty ( ) || plain.width > MESH_PICTURE_SIDE || plain.height > MESH_PICTURE_SIDE )
		return made;

	stock::list < image::picture > levels;
	gpu::texture_desc desc;

	if ( !image::mip_chain ( plain, image::filter::BOX, levels ) || levels.empty ( ) )
		return made;

	desc.width = plain.width;
	desc.height = plain.height;
	desc.mips = levels.count ( );
	desc.pixels = gpu::format::RGBA8_UNORM;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
	desc.name = "model picture";
	made = gpu::texture_make ( drawer.on, desc );

	bool sent = made.value != 0;

	for ( int32_t level = 0; sent && level < levels.count ( ); level++ )
		sent = gpu::upload_to_texture ( list, made, level, 0, levels [ level ].pixels, levels [ level ].row_bytes ( ) );

	if ( made.value && !sent ) {

		gpu::texture_destroy ( drawer.on, made );
		made = gpu::texture ( );

	}

	return made;

}

gpu::bind_set graphics::meshes_lamp_set ( mesh_drawer& drawer, int64_t offset ) {

	uint32_t buffer = drawer.lamp_memory.buffer.value;
	gpu::texture sky = meshes_sky_texture ( drawer );

	for ( const mesh_lamp_set& one : drawer.lamp_sets )
		if ( one.buffer == buffer && one.offset == offset && one.sky == sky.value )
			return one.set;

	bool stale = false;

	for ( const mesh_lamp_set& one : drawer.lamp_sets )
		stale = stale || one.buffer != buffer || one.sky != sky.value;

	if ( stale || drawer.lamp_sets.count ( ) >= MESH_LAMP_SETS_MOST ) {

		for ( const mesh_lamp_set& one : drawer.lamp_sets )
			gpu::bind_set_destroy ( drawer.on, one.set );

		drawer.lamp_sets.clear ( );

	}

	gpu::bind_item items [ 6 ];
	mesh_lamp_set made;

	items [ 0 ].slot = drawer.lamp_binding;
	items [ 0 ].data = drawer.lamp_memory.buffer;
	items [ 0 ].offset = offset;
	items [ 0 ].size = MESH_LIGHT_BYTES;
	items [ 1 ].slot = drawer.shadow_binding;
	items [ 1 ].picture = gpu::texture_view ( drawer.on, drawer.shadow_color );
	items [ 2 ].slot = drawer.shadow_filter_binding;
	items [ 2 ].filter = drawer.shadow_filter;
	items [ 3 ].slot = drawer.lamp_shadow_binding;
	items [ 3 ].picture = gpu::texture_view ( drawer.on, drawer.lamp_shadow_color );
	items [ 4 ].slot = drawer.sky_binding;
	items [ 4 ].picture = gpu::texture_view ( drawer.on, sky );
	items [ 5 ].slot = drawer.sky_filter_binding;
	items [ 5 ].filter = drawer.sky_filter;
	made.buffer = buffer;
	made.offset = offset;
	made.sky = sky.value;
	made.set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 1 ], items, 6 );

	if ( made.set.value )
		drawer.lamp_sets.push ( made );

	return made.set;

}

void graphics::meshes_lamp_write ( const mesh_lamp& lamp, float* out ) {

	for ( int32_t i = 0; i < 3; i++ ) {

		out [ i ] = lamp.position [ i ];
		out [ 4 + i ] = lamp.color [ i ];
		out [ 8 + i ] = lamp.toward [ i ];

	}

	out [ 3 ] = lamp.range > 0.0f ? lamp.range : 0.0001f;
	out [ 7 ] = lamp.spot ? 1.0f : 0.0f;
	out [ 11 ] = lamp.outer;
	out [ 12 ] = lamp.inner > lamp.outer ? lamp.inner : lamp.outer + 0.0001f;
	out [ 13 ] = static_cast < float > ( lamp.shadow_first );
	out [ 14 ] = lamp.shadow_first >= 0 ? static_cast < float > ( lamp.shadow_tiles ) : 0.0f;
	out [ 15 ] = 1.0f / static_cast < float > ( MESH_LAMP_TILE_SIZE );

}

bool graphics::meshes_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth ) {

	drawer = mesh_drawer ( );
	drawer.on = on;
	drawer.reliefs.color = color;
	drawer.reliefs.depth = depth;
	drawer.instances.name = "mesh instances";
	drawer.lamp_memory.name = "mesh lamps";
	drawer.lamp_memory.uses = GPU_BUFFER_STORAGE;
	drawer.lamp_memory.alignment = stock::max < int64_t > ( gpu::device_limits ( on ).storage_offset_alignment, 16 );

	shade::result vertex_code;
	shade::result pixel_code;

	if ( !shaders_compile ( mesh_shader_source, "mesh_vertex", vertex_code, drawer.problem ) || !shaders_compile ( mesh_shader_source, "mesh_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::pipeline_desc desc;

	drawer.vertex = shaders_make ( on, vertex_code );
	drawer.pixel = shaders_make ( on, pixel_code );

	if ( !shaders_layouts ( on, stages, 2, drawer.layouts ) || !drawer.vertex.value || !drawer.pixel.value ) {

		drawer.problem = stock::text ( "the mesh shaders or layouts could not be made" );

		return false;

	}

	drawer.lamp_binding = shaders_binding ( pixel_code.reflect, "mesh_lamps" );
	drawer.shadow_binding = shaders_binding ( pixel_code.reflect, "mesh_shadow" );
	drawer.shadow_filter_binding = shaders_binding ( pixel_code.reflect, "mesh_shadow_filter" );
	drawer.lamp_shadow_binding = shaders_binding ( pixel_code.reflect, "mesh_lamp_shadow" );
	drawer.sky_binding = shaders_binding ( pixel_code.reflect, "mesh_sky" );
	drawer.sky_filter_binding = shaders_binding ( pixel_code.reflect, "mesh_sky_filter" );
	drawer.material_bindings [ 0 ] = shaders_binding ( pixel_code.reflect, "mesh_picture" );
	drawer.material_bindings [ 1 ] = shaders_binding ( pixel_code.reflect, "mesh_bumps" );
	drawer.material_bindings [ 2 ] = shaders_binding ( pixel_code.reflect, "mesh_finish" );
	drawer.material_bindings [ 3 ] = shaders_binding ( pixel_code.reflect, "mesh_glow" );
	drawer.material_bindings [ 4 ] = shaders_binding ( pixel_code.reflect, "mesh_shade" );
	drawer.picture_filter_binding = shaders_binding ( pixel_code.reflect, "mesh_picture_filter" );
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

	for ( int32_t i = 0; i < 7; i++ )
		desc.attributes [ 4 + i ] = gpu::vertex_attribute { 4 + i, 1, gpu::vertex_format::FLOAT4, i * 16 };

	desc.attribute_count = 11;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = color;
	desc.blends [ 0 ] = gpu::blend_alpha ( );
	desc.color_count = 1;
	desc.depth = depth;
	desc.depth_test = true;
	desc.depth_write = true;
	desc.depth_compare = gpu::compare::GREATER_EQUAL;
	desc.name = "meshes";
	drawer.pipeline = gpu::pipeline_make ( on, desc );
	desc.depth_write = false;
	desc.name = "glass";
	drawer.glass = gpu::pipeline_make ( on, desc );
	desc.blends [ 0 ].color_from = gpu::blend_factor::SOURCE_ALPHA;
	desc.blends [ 0 ].color_to = gpu::blend_factor::ONE;
	desc.blends [ 0 ].alpha_from = gpu::blend_factor::ZERO;
	desc.blends [ 0 ].alpha_to = gpu::blend_factor::ONE;
	desc.name = "shine";
	drawer.shine = gpu::pipeline_make ( on, desc );

	if ( !drawer.pipeline.value || !drawer.glass.value || !drawer.shine.value ) {

		drawer.problem = stock::text ( "the mesh pipeline could not be made" );

		return false;

	}

	if ( !skinning_begin ( drawer.skinned, on, drawer.pixel, drawer.layouts, color, depth ) ) {

		drawer.problem = drawer.skinned.problem;

		return false;

	}

	solids_build ( drawer.solids );

	gpu::texture_desc blank;
	gpu::sampler_desc smooth;

	blank.width = 1;
	blank.height = 1;
	blank.pixels = gpu::format::RGBA8_UNORM;
	blank.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
	blank.name = "mesh white";
	smooth.u = gpu::address::REPEAT;
	smooth.v = gpu::address::REPEAT;
	smooth.name = "mesh pictures";
	drawer.white = gpu::texture_make ( on, blank );
	blank.name = "mesh flat";
	drawer.flat = gpu::texture_make ( on, blank );
	blank.width = MESH_DOT_SIDE;
	blank.height = MESH_DOT_SIDE;
	blank.name = "mesh dot";
	drawer.dot = gpu::texture_make ( on, blank );
	drawer.picture_filter = gpu::sampler_make ( on, smooth );

	if ( !drawer.white.value || !drawer.flat.value || !drawer.dot.value || !drawer.picture_filter.value ) {

		drawer.problem = stock::text ( "the mesh white picture or filter could not be made" );

		return false;

	}

	gpu::buffer_desc points;
	gpu::buffer_desc indices;

	points.size = static_cast < int64_t > ( drawer.solids.points.count ( ) ) * SOLIDS_POINT_BYTES;
	points.uses = GPU_BUFFER_VERTEX | GPU_BUFFER_COPY_TARGET;
	points.name = "solid points";
	indices.size = static_cast < int64_t > ( drawer.solids.indices.count ( ) ) * 4;
	indices.uses = GPU_BUFFER_INDEX | GPU_BUFFER_COPY_TARGET;
	indices.name = "solid indices";
	drawer.points = gpu::buffer_make ( on, points );
	drawer.indices = gpu::buffer_make ( on, indices );

	if ( !drawer.points.value || !drawer.indices.value ) {

		drawer.problem = stock::text ( "the solid buffers could not be made" );

		return false;

	}

	return meshes_shadows_begin ( drawer, on ) && meshes_lines_begin ( drawer, on, color, depth ) && meshes_sky_begin ( drawer, on, color, depth );

}

bool graphics::meshes_sky_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth ) {

	shade::result vertex_code;
	shade::result pixel_code;

	if ( !shaders_compile ( mesh_sky_source, "sky_vertex", vertex_code, drawer.problem ) || !shaders_compile ( mesh_sky_source, "sky_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::pipeline_desc desc;

	drawer.sky_vertex = shaders_make ( on, vertex_code );
	drawer.sky_pixel = shaders_make ( on, pixel_code );

	if ( !shaders_layouts ( on, stages, 2, drawer.sky_layouts ) || !drawer.sky_vertex.value || !drawer.sky_pixel.value ) {

		drawer.problem = stock::text ( "the sky shaders or layouts could not be made" );

		return false;

	}

	gpu::sampler_desc filter;

	filter.larger = gpu::filter::LINEAR;
	filter.smaller = gpu::filter::LINEAR;
	filter.between_mips = gpu::filter::LINEAR;
	filter.u = gpu::address::REPEAT;
	filter.v = gpu::address::CLAMP;
	filter.w = gpu::address::CLAMP;
	filter.name = "sky";
	drawer.sky_filter = gpu::sampler_make ( on, filter );
	drawer.panorama_binding = shaders_binding ( pixel_code.reflect, "sky_panorama" );
	drawer.panorama_filter_binding = shaders_binding ( pixel_code.reflect, "sky_panorama_filter" );
	desc.vertex = drawer.sky_vertex;
	desc.pixel = drawer.sky_pixel;
	desc.layout_count = 2;
	desc.layouts [ 0 ] = drawer.sky_layouts [ 0 ];
	desc.layouts [ 1 ] = drawer.sky_layouts [ 1 ];
	desc.draw_data_size = MESH_SKY_DRAW_DATA;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = color;
	desc.color_count = 1;
	desc.depth = depth;
	desc.depth_test = false;
	desc.depth_write = false;
	desc.name = "sky";
	drawer.sky_pipeline = gpu::pipeline_make ( on, desc );

	if ( !drawer.sky_pipeline.value || !drawer.sky_filter.value ) {

		drawer.problem = stock::text ( "the sky pipeline could not be made" );

		return false;

	}

	return true;

}

void graphics::meshes_sky_data ( const mesh_light& light, const float* view_projection, const float* eye, float* out ) {

	stock::matrix4 both;
	stock::matrix4 back;

	for ( int32_t i = 0; i < MESH_SKY_DRAW_DATA / 4; i++ )
		out [ i ] = 0.0f;

	stock::bytes_copy ( &both, view_projection, 64 );

	if ( !stock::invert ( both, back ) )
		return;

	const stock::vector4 columns [ 3 ] = { back.columns [ 0 ], back.columns [ 1 ], back.columns [ 2 ] + back.columns [ 3 ] };

	for ( int32_t c = 0; c < 3; c++ ) {

		out [ c * 4 ] = columns [ c ].x - eye [ 0 ] * columns [ c ].w;
		out [ c * 4 + 1 ] = columns [ c ].y - eye [ 1 ] * columns [ c ].w;
		out [ c * 4 + 2 ] = columns [ c ].z - eye [ 2 ] * columns [ c ].w;

	}

	stock::vector3 toward = stock::normalize ( stock::vector3 { -light.sun [ 0 ], -light.sun [ 1 ], -light.sun [ 2 ] } );

	out [ 12 ] = toward.x;
	out [ 13 ] = toward.y;
	out [ 14 ] = toward.z;
	out [ 15 ] = stock::cos ( stock::clamp ( light.sun_size, 0.0f, 20.0f ) * 0.5f * stock::pi_float / 180.0f );

	for ( int32_t i = 0; i < 3; i++ ) {

		out [ 16 + i ] = light.sun_color [ i ];
		out [ 20 + i ] = light.sky_top [ i ];
		out [ 24 + i ] = light.sky_horizon [ i ];
		out [ 28 + i ] = light.sky_ground [ i ];

	}

	out [ 19 ] = light.sun_size > 0.0f ? MESH_SUN_DISC_BRIGHT : 0.0f;

}

bool graphics::meshes_sky_ready ( const mesh_drawer& drawer, const mesh_light& light ) {

	return light.sky && !light.sky_picture.empty ( ) && light.sky_picture == drawer.sky_path && drawer.sky_picture.value != 0;

}

gpu::texture graphics::meshes_sky_texture ( const mesh_drawer& drawer ) {

	return drawer.sky_picture.value ? drawer.sky_picture : drawer.white;

}

gpu::bind_set graphics::meshes_panorama_set ( mesh_drawer& drawer ) {

	gpu::texture picture = meshes_sky_texture ( drawer );

	if ( drawer.panorama_set.value && drawer.panorama_texture == picture.value )
		return drawer.panorama_set;

	gpu::bind_set_destroy ( drawer.on, drawer.panorama_set );

	gpu::bind_item items [ 2 ];

	items [ 0 ].slot = drawer.panorama_binding;
	items [ 0 ].picture = gpu::texture_view ( drawer.on, picture );
	items [ 1 ].slot = drawer.panorama_filter_binding;
	items [ 1 ].filter = drawer.sky_filter;
	drawer.panorama_set = gpu::bind_set_make ( drawer.on, drawer.sky_layouts [ 1 ], items, 2 );
	drawer.panorama_texture = picture.value;

	return drawer.panorama_set;

}

void graphics::meshes_sky_basis ( const float* d, float* out ) {

	out [ 0 ] = 0.282095f;
	out [ 1 ] = 0.488603f * d [ 1 ];
	out [ 2 ] = 0.488603f * d [ 2 ];
	out [ 3 ] = 0.488603f * d [ 0 ];
	out [ 4 ] = 1.092548f * d [ 0 ] * d [ 1 ];
	out [ 5 ] = 1.092548f * d [ 1 ] * d [ 2 ];
	out [ 6 ] = 0.315392f * ( 3.0f * d [ 2 ] * d [ 2 ] - 1.0f );
	out [ 7 ] = 1.092548f * d [ 0 ] * d [ 2 ];
	out [ 8 ] = 0.546274f * ( d [ 0 ] * d [ 0 ] - d [ 1 ] * d [ 1 ] );

}

void graphics::meshes_sky_sh ( const image::picture& panorama, float* out ) {

	const float bands [ MESH_SH_TERMS ] = { 1.0f, 2.0f / 3.0f, 2.0f / 3.0f, 2.0f / 3.0f, 0.25f, 0.25f, 0.25f, 0.25f, 0.25f };
	double sums [ MESH_SH_TERMS * 3 ] = { };

	for ( int32_t i = 0; i < MESH_SH_TERMS * 3; i++ )
		out [ i ] = 0.0f;

	if ( panorama.empty ( ) || panorama.form != image::layout::RGBA32F )
		return;

	float wide = static_cast < float > ( panorama.width );
	float high = static_cast < float > ( panorama.height );

	for ( int32_t y = 0; y < panorama.height; y++ ) {

		float theta = ( static_cast < float > ( y ) + 0.5f ) / high * stock::pi_float;
		float rise = stock::cos ( theta );
		float spread = stock::sin ( theta );
		float area = ( 2.0f * stock::pi_float / wide ) * ( stock::pi_float / high ) * spread;
		const uint8_t* row = panorama.row ( y );

		for ( int32_t x = 0; x < panorama.width; x++ ) {

			float phi = ( ( static_cast < float > ( x ) + 0.5f ) / wide - 0.5f ) * 2.0f * stock::pi_float;
			float d [ 3 ] = { spread * stock::sin ( phi ), rise, -spread * stock::cos ( phi ) };
			float basis [ MESH_SH_TERMS ] = { };
			float color [ 4 ] = { };

			stock::bytes_copy ( color, row + x * 16, 16 );
			meshes_sky_basis ( d, basis );

			for ( int32_t k = 0; k < MESH_SH_TERMS; k++ )
				for ( int32_t c = 0; c < 3; c++ )
					sums [ k * 3 + c ] += static_cast < double > ( stock::max ( color [ c ], 0.0f ) * basis [ k ] * area );

		}

	}

	for ( int32_t k = 0; k < MESH_SH_TERMS; k++ )
		for ( int32_t c = 0; c < 3; c++ )
			out [ k * 3 + c ] = static_cast < float > ( sums [ k * 3 + c ] ) * bands [ k ];

}

bool graphics::meshes_sky_load ( mesh_drawer& drawer, gpu::commands list, const stock::text& path ) {

	if ( path == drawer.sky_path )
		return drawer.sky_picture.value != 0;

	tools::mark_scope loading ( tools::marks_text ( path ), tools::mark_group::LOAD );

	gpu::texture_destroy ( drawer.on, drawer.sky_picture );
	drawer.sky_picture = gpu::texture ( );
	drawer.sky_path = path;
	drawer.sky_levels = 0;
	drawer.sky_problem = stock::text ( );

	bool rooted = path.find ( ":" ) >= 0 || path.starts ( "/" ) || drawer.content_root.empty ( );
	stock::text full = rooted ? path : stock::path_join ( drawer.content_root, path );
	stock::list < uint8_t > bytes;
	image::picture read;
	image::picture plain;

	if ( os::file_load ( full, bytes ) != os::file_error::NONE ) {

		drawer.sky_problem = stock::text ( stock::writer ( ).add ( "the sky picture " ).add ( path ).add ( " cannot be read" ).get ( ) );

		return false;

	}

	bool decoded = image::hdr_read ( bytes.data ( ), bytes.count ( ), read ) == image::status::OK || image::png_read ( bytes.data ( ), bytes.count ( ), read ) == image::status::OK || image::jpeg_read ( bytes.data ( ), bytes.count ( ), read ) == image::status::OK || image::tga_read ( bytes.data ( ), bytes.count ( ), read ) == image::status::OK || image::bmp_read ( bytes.data ( ), bytes.count ( ), read ) == image::status::OK;
	stock::list < image::picture > levels;

	if ( !decoded || !image::convert ( read, image::layout::RGBA32F, plain ) || !image::mip_chain ( plain, image::filter::BOX, levels ) || levels.empty ( ) ) {

		drawer.sky_problem = stock::text ( stock::writer ( ).add ( "the sky picture " ).add ( path ).add ( " is not a picture Lathe reads" ).get ( ) );

		return false;

	}

	int32_t first = 0;

	while ( first + 1 < levels.count ( ) && levels [ first ].width > MESH_SKY_SIDE )
		first++;

	int32_t small = first;

	while ( small + 1 < levels.count ( ) && levels [ small ].width > MESH_SKY_SH_SIDE )
		small++;

	meshes_sky_sh ( levels [ small ], drawer.sky_sh );

	gpu::texture_desc desc;

	desc.width = levels [ first ].width;
	desc.height = levels [ first ].height;
	desc.mips = levels.count ( ) - first;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
	desc.name = "sky picture";
	drawer.sky_picture = gpu::texture_make ( drawer.on, desc );

	bool sent = drawer.sky_picture.value != 0;
	stock::list < uint16_t > halves;

	for ( int32_t level = first; sent && level < levels.count ( ); level++ ) {

		const image::picture& one = levels [ level ];

		halves.resize ( one.width * one.height * 4 );

		for ( int32_t y = 0; y < one.height; y++ ) {

			const uint8_t* row = one.row ( y );

			for ( int32_t x = 0; x < one.width * 4; x++ ) {

				float value = 0.0f;

				stock::bytes_copy ( &value, row + x * 4, 4 );
				halves [ y * one.width * 4 + x ] = stock::half_from_float ( stock::clamp ( value, 0.0f, MESH_SKY_BRIGHTEST ) );

			}

		}

		sent = gpu::upload_to_texture ( list, drawer.sky_picture, level - first, 0, halves.data ( ), static_cast < int64_t > ( one.width ) * 8 );

	}

	if ( !sent ) {

		gpu::texture_destroy ( drawer.on, drawer.sky_picture );
		drawer.sky_picture = gpu::texture ( );
		drawer.sky_problem = stock::text ( "the sky picture could not be sent to the graphics card" );

		return false;

	}

	drawer.sky_levels = levels.count ( ) - first;

	return true;

}

void graphics::meshes_end ( mesh_drawer& drawer ) {

	gpu::pipeline_destroy ( drawer.on, drawer.pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.glass );
	gpu::pipeline_destroy ( drawer.on, drawer.shine );
	gpu::pipeline_destroy ( drawer.on, drawer.lines );
	gpu::pipeline_destroy ( drawer.on, drawer.shadow_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.sky_pipeline );
	gpu::shader_destroy ( drawer.on, drawer.sky_vertex );
	gpu::shader_destroy ( drawer.on, drawer.sky_pixel );
	gpu::bind_set_destroy ( drawer.on, drawer.panorama_set );
	gpu::texture_destroy ( drawer.on, drawer.sky_picture );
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
	gpu::texture_destroy ( drawer.on, drawer.lamp_shadow_color );
	gpu::texture_destroy ( drawer.on, drawer.lamp_shadow_depth );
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

	for ( const mesh_material_set& one : drawer.materials )
		gpu::bind_set_destroy ( drawer.on, one.set );

	gpu::texture_destroy ( drawer.on, drawer.white );
	gpu::texture_destroy ( drawer.on, drawer.flat );
	gpu::texture_destroy ( drawer.on, drawer.dot );
	gpu::sampler_destroy ( drawer.on, drawer.picture_filter );

	gpu::buffer_destroy ( drawer.on, drawer.points );
	gpu::buffer_destroy ( drawer.on, drawer.indices );
	instances_drop ( drawer.on, drawer.instances );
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

		drawer.white_filled = gpu::upload_to_texture ( list, drawer.white, 0, 0, white, 4 ) && gpu::upload_to_texture ( list, drawer.flat, 0, 0, flat, 4 ) && gpu::upload_to_texture ( list, drawer.dot, 0, 0, dot, MESH_DOT_SIDE * 4 );

		if ( !drawer.white_filled )
			return false;

	}

	if ( drawer.filled )
		return true;

	bool fine = gpu::upload_to_buffer ( list, drawer.points, 0, drawer.solids.points.data ( ), static_cast < int64_t > ( drawer.solids.points.count ( ) ) * SOLIDS_POINT_BYTES ) && gpu::upload_to_buffer ( list, drawer.indices, 0, drawer.solids.indices.data ( ), static_cast < int64_t > ( drawer.solids.indices.count ( ) ) * 4 );

	drawer.filled = fine;

	return fine;

}

bool graphics::meshes_draw ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, float pixels_high, const mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	bool panorama = meshes_sky_ready ( drawer, light );
	float turn = light.sky_turn * stock::pi_float / 180.0f;

	if ( light.sky && drawer.sky_pipeline.value ) {

		float sky [ MESH_SKY_DRAW_DATA / 4 ] = { };
		gpu::bind_set pictured = meshes_panorama_set ( drawer );

		meshes_sky_data ( light, view_projection, eye, sky );

		if ( panorama ) {

			sky [ 3 ] = stock::cos ( turn );
			sky [ 7 ] = stock::sin ( turn );
			sky [ 11 ] = light.sky_intensity;
			sky [ 19 ] = 0.0f;

		}

		if ( !pictured.value || !gpu::pipeline_set ( list, drawer.sky_pipeline ) || !gpu::bind_set_use ( list, 1, pictured ) || !gpu::draw_data ( list, sky, MESH_SKY_DRAW_DATA ) || !gpu::draw ( list, 3 ) )
			return false;

	}

	if ( count <= 0 && !standing )
		return true;

	float constants [ MESH_DRAW_DATA / 4 ] = { };
	float head [ MESH_LIGHT_HEAD_BYTES / 4 ] = { };
	int32_t lamps = stock::clamp ( light.lamp_count, 0, MESH_LAMPS_MOST );
	int64_t lamp_offset = 0;
	uint8_t* lamp_into = instances_take ( drawer.on, drawer.lamp_memory, MESH_LIGHT_BYTES, lamp_offset );

	if ( !lamp_into )
		return false;

	meshes_light_head ( light, drawer.shadow_size, head );

	if ( panorama ) {

		for ( int32_t k = 0; k < MESH_SH_TERMS; k++ )
			for ( int32_t c = 0; c < 3; c++ )
				head [ ( MESH_LIGHT_SH + k ) * 4 + c ] = drawer.sky_sh [ k * 3 + c ] * light.sky_intensity;

		head [ MESH_LIGHT_PANORAMA * 4 ] = stock::cos ( turn );
		head [ MESH_LIGHT_PANORAMA * 4 + 1 ] = stock::sin ( turn );
		head [ MESH_LIGHT_PANORAMA * 4 + 2 ] = static_cast < float > ( stock::max ( drawer.sky_levels - 1, 0 ) );
		head [ MESH_LIGHT_PANORAMA * 4 + 3 ] = light.sky_intensity;

	}

	stock::bytes_copy ( lamp_into, head, MESH_LIGHT_HEAD_BYTES );
	stock::bytes_copy ( lamp_into + MESH_LAMP_MATRICES_AT * 16, light.lamp_matrices, MESH_LAMP_TILES * 64 );

	for ( int32_t i = 0; i < lamps; i++ ) {

		float written [ MESH_LAMP_BYTES / 4 ] = { };

		meshes_lamp_write ( light.lamps [ i ], written );
		stock::bytes_copy ( lamp_into + MESH_LIGHT_HEAD_BYTES + static_cast < int64_t > ( i ) * MESH_LAMP_BYTES, written, MESH_LAMP_BYTES );

	}

	gpu::bind_set lamp_set = meshes_lamp_set ( drawer, lamp_offset );

	for ( int32_t i = 0; i < 16; i++ )
		constants [ i ] = view_projection [ i ];

	for ( int32_t i = 0; i < 3; i++ ) {

		constants [ 16 + i ] = light.sun [ i ];
		constants [ 20 + i ] = light.sun_color [ i ];
		constants [ 24 + i ] = light.ambient [ i ];
		constants [ 28 + i ] = eye [ i ];

	}

	constants [ 31 ] = static_cast < float > ( lamps );

	const gpu::texture blank [ MESH_MATERIAL_PICTURES ] = { drawer.white, drawer.flat, drawer.white, drawer.white, drawer.white };
	gpu::bind_set plain = meshes_material_set ( drawer, blank );
	bool fine = lamp_set.value && plain.value && gpu::pipeline_set ( list, drawer.pipeline ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 1, lamp_set ) && gpu::bind_set_use ( list, 2, plain ) && gpu::vertices_set ( list, 0, drawer.points, 0 ) && gpu::indices_set ( list, drawer.indices, 0, true );

	fine = fine && meshes_draw_solids ( drawer, list, items, count, false );

	if ( fine && standing )
		fine = meshes_draw_batch ( drawer, list, view_projection, eye, pixels_high, light.origin, *standing );

	return fine && meshes_draw_files ( drawer, list, items, count, false ) && meshes_draw_pictures ( drawer, list, items, count, false ) && reliefs_draw ( drawer, list, constants, lamp_set, items, count ) && meshes_draw_skinned ( drawer, list, constants, MESH_DRAW_DATA, lamp_set, items, count, false ) && meshes_draw_blended ( drawer, list, constants, lamp_set, eye, items, count );

}

void graphics::meshes_blended_order ( mesh_drawer& drawer, const float* eye, const mesh_item* items, int32_t count ) {

	drawer.blended.clear ( );
	drawer.blended_far.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		if ( items [ i ].blend == MESH_BLEND_OPAQUE )
			continue;

		float dx = items [ i ].model [ 12 ] - eye [ 0 ];
		float dy = items [ i ].model [ 13 ] - eye [ 1 ];
		float dz = items [ i ].model [ 14 ] - eye [ 2 ];
		float far = dx * dx + dy * dy + dz * dz;
		int32_t at = drawer.blended.count ( );

		drawer.blended.push ( i );
		drawer.blended_far.push ( far );

		while ( at > 0 && drawer.blended_far [ at - 1 ] < far ) {

			drawer.blended [ at ] = drawer.blended [ at - 1 ];
			drawer.blended_far [ at ] = drawer.blended_far [ at - 1 ];
			at--;

		}

		drawer.blended [ at ] = i;
		drawer.blended_far [ at ] = far;

	}

}

bool graphics::meshes_draw_blended ( mesh_drawer& drawer, gpu::commands list, const float* constants, gpu::bind_set lamps, const float* eye, const mesh_item* items, int32_t count ) {

	meshes_blended_order ( drawer, eye, items, count );

	if ( drawer.blended.empty ( ) )
		return true;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( drawer.blended.count ( ) ) * MESH_INSTANCE_BYTES, offset );

	if ( !into )
		return false;

	for ( int32_t k = 0; k < drawer.blended.count ( ); k++ ) {

		const mesh_item& one = items [ drawer.blended [ k ] ];
		float surface [ 4 ] = { one.metal, one.rough, 1.0f, one.cutout };
		float glow [ 4 ] = { one.glow [ 0 ], one.glow [ 1 ], one.glow [ 2 ], 0.0f };
		uint8_t* at = into + static_cast < int64_t > ( k ) * MESH_INSTANCE_BYTES;

		stock::bytes_copy ( at, one.model, 64 );
		stock::bytes_copy ( at + 64, one.color, 16 );
		stock::bytes_copy ( at + 80, surface, 16 );
		stock::bytes_copy ( at + 96, glow, 16 );

	}

	gpu::buffer instances = drawer.instances.buffer;
	int32_t from = 0;
	bool fine = true;

	while ( fine && from < drawer.blended.count ( ) ) {

		const mesh_item& first = items [ drawer.blended [ from ] ];
		int32_t until = from + 1;

		while ( until < drawer.blended.count ( ) && items [ drawer.blended [ until ] ].blend == first.blend && items [ drawer.blended [ until ] ].shape == first.shape && items [ drawer.blended [ until ] ].round == first.round && items [ drawer.blended [ until ] ].picture == first.picture )
			until++;

		gpu::texture picture = first.picture.empty ( ) ? ( first.round ? drawer.dot : drawer.white ) : meshes_picture_found ( drawer, first.picture );

		if ( picture.value ) {

			const gpu::texture pictures [ MESH_MATERIAL_PICTURES ] = { picture, drawer.flat, drawer.white, drawer.white, drawer.white };
			gpu::bind_set look = meshes_material_set ( drawer, pictures );
			const solid_range& range = drawer.solids.ranges [ 0 ] [ static_cast < int32_t > ( first.shape ) ];

			fine = look.value && gpu::pipeline_set ( list, first.blend == MESH_BLEND_ADD ? drawer.shine : drawer.glass ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 1, lamps ) && gpu::bind_set_use ( list, 2, look ) && gpu::vertices_set ( list, 0, drawer.points, 0 ) && gpu::vertices_set ( list, 1, instances, offset ) && gpu::indices_set ( list, drawer.indices, 0, true ) && gpu::draw_indexed ( list, range.index_count, until - from, range.first_index, 0, from );
			drawer.draws++;

		}

		from = until;

	}

	return fine;

}