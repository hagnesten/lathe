#include "graphics/post/post.h"
#include "graphics/lensing/lensing.h"
#include "graphics/exposure/exposure.h"
#include "graphics/enlarging/enlarging.h"
#include "graphics/focusing/focusing.h"
#include "graphics/fogs/fogs.h"
#include "graphics/glows/glows.h"
#include "graphics/graining/graining.h"
#include "graphics/lens/lens.h"
#include "graphics/softening/softening.h"
#include "graphics/spreading/spreading.h"
#include "graphics/streaks/streaks.h"
#include "graphics/steadying/steadying.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "gpu/frames/frames.h"
#include "tools/profiler/marks/marks.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/roots/roots.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::post_shader_head =
	"struct post_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 uv;\n"
	"}\n"
	"\n"
	"[draw] uniform post_knobs {\n"
	"\tfloat4 a;\n"
	"\tfloat4 b;\n"
	"\tfloat4 c;\n"
	"\tfloat4 d;\n"
	"\tfloat4 e;\n"
	"\tfloat4 f;\n"
	"\tfloat4 g;\n"
	"\tfloat4 h;\n"
	"}\n"
	"\n"
	"[material] texture2d post_source;\n"
	"[material] texture2d post_glow;\n"
	"[material] texture2d post_eye;\n"
	"[material] texture2d post_around;\n"
	"[material] texture2d post_grading;\n"
	"[material] texture2d post_table;\n"
	"[material] texture2d post_dirt;\n"
	"[material] texture2d post_palettes;\n"
	"[material] texture2d post_marks;\n"
	"[material] sampler post_filter;\n"
	"\n"
	"vertex post_to_pixel post_vertex ( uint corner : vertex_index ) {\n"
	"\tpost_to_pixel out;\n"
	"\tfloat2 at = float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) );\n"
	"\tout.position = float4 ( at.x * 2.0 - 1.0, at.y * 2.0 - 1.0, 0, 1 );\n"
	"\tout.uv = float2 ( at.x, 1.0 - at.y );\n"
	"\treturn out;\n"
	"}\n"
	"\n";

constinit const char* const graphics::post_shader_source =
	"float3 post_bright ( float3 light ) {\n"
	"\tfloat3 sum = light * post_knobs.b.x;\n"
	"\tif ( post_knobs.b.z > 0.5 )\n"
	"\t\tsum = sum * exp2 ( load ( post_eye, int2 ( 0, 0 ), 0 ).r );\n"
	"\tfloat bright = max ( max ( sum.r, sum.g ), sum.b );\n"
	"\tfloat knee = post_knobs.a.z * 0.5 + 0.00001;\n"
	"\tfloat soft = clamp ( bright - post_knobs.a.z + knee, 0.0, 2.0 * knee );\n"
	"\tsoft = soft * soft / ( 4.0 * knee );\n"
	"\tsum = sum * ( max ( soft, bright - post_knobs.a.z ) / max ( bright, 0.00001 ) );\n"
	"\treturn clamp ( sum, float3 ( 0.0 ), float3 ( post_knobs.b.y ) );\n"
	"}\n"
	"\n"
	"pixel float4 post_down ( post_to_pixel from ) {\n"
	"\tfloat2 t = post_knobs.a.xy;\n"
	"\tfloat3 sum = sample ( post_source, post_filter, from.uv + float2 ( -t.x, -t.y ) ).rgb;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( t.x, -t.y ) ).rgb;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( -t.x, t.y ) ).rgb;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( t.x, t.y ) ).rgb;\n"
	"\tsum = sum * 0.25;\n"
	"\tif ( post_knobs.a.w > 0.5 )\n"
	"\t\tsum = post_bright ( sum );\n"
	"\treturn float4 ( max ( sum, float3 ( 0.0 ) ), 1 );\n"
	"}\n"
	"\n"
	"pixel float4 post_up ( post_to_pixel from ) {\n"
	"\tfloat2 t = post_knobs.a.xy;\n"
	"\tfloat3 sum = sample ( post_source, post_filter, from.uv ).rgb * 4.0;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( t.x, 0 ) ).rgb * 2.0;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( -t.x, 0 ) ).rgb * 2.0;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( 0, t.y ) ).rgb * 2.0;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( 0, -t.y ) ).rgb * 2.0;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( t.x, t.y ) ).rgb;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( -t.x, t.y ) ).rgb;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( t.x, -t.y ) ).rgb;\n"
	"\tsum += sample ( post_source, post_filter, from.uv + float2 ( -t.x, -t.y ) ).rgb;\n"
	"\treturn float4 ( sum * ( post_knobs.a.z / 16.0 ), 0 );\n"
	"}\n"
	"\n"
	"float3 post_shown ( float3 light ) {\n"
	"\tfloat3 c = clamp ( light, float3 ( 0.0 ), float3 ( 1.0 ) );\n"
	"\tfloat3 high = pow ( c, float3 ( 1.0 / 2.4 ) ) * 1.055 - float3 ( 0.055 );\n"
	"\treturn lerp ( high, c * 12.92, step ( c, float3 ( 0.0031308 ) ) );\n"
	"}\n"
	"\n"
	"float post_luma ( float3 c ) {\n"
	"\tfloat l = dot ( max ( c, float3 ( 0.0 ) ), float3 ( 0.2126, 0.7152, 0.0722 ) );\n"
	"\treturn sqrt ( l / ( 1.0 + l ) );\n"
	"}\n"
	"\n"
	"float4 post_grading_row ( int row ) {\n"
	"\treturn load ( post_grading, int2 ( row, 0 ), 0 );\n"
	"}\n"
	"\n"
	"float3 post_soft ( float3 c, float4 tone, float share ) {\n"
	"\tfloat3 soft = c * c * ( float3 ( 1.0 ) - tone.rgb * 2.0 ) + c * tone.rgb * 2.0;\n"
	"\treturn lerp ( c, soft, tone.a * share );\n"
	"}\n"
	"\n"
	"float3 post_wheels ( float3 shown ) {\n"
	"\tfloat3 lift = post_grading_row ( 3 ).rgb;\n"
	"\tfloat3 c = shown * post_grading_row ( 5 ).rgb;\n"
	"\tc = clamp ( c + lift * ( float3 ( 1.0 ) - c ), float3 ( 0.0 ), float3 ( 1.0 ) );\n"
	"\tc = pow ( c, post_grading_row ( 4 ).rgb );\n"
	"\tfloat share = clamp ( dot ( c, float3 ( 0.2126, 0.7152, 0.0722 ) ) + post_grading_row ( 8 ).x * 0.5, 0.0, 1.0 );\n"
	"\treturn post_soft ( post_soft ( c, post_grading_row ( 6 ), 1.0 - share ), post_grading_row ( 7 ), share );\n"
	"}\n"
	"\n"
	"float3 post_hues ( float3 c ) {\n"
	"\tfloat high = max ( max ( c.r, c.g ), c.b );\n"
	"\tfloat low = min ( min ( c.r, c.g ), c.b );\n"
	"\tfloat wide = high - low;\n"
	"\tif ( post_grading_row ( 8 ).w < 0.5 || wide < 0.0001 )\n"
	"\t\treturn c;\n"
	"\tfloat hue = high == c.r ? ( c.g - c.b ) / wide + 6.0 : high == c.g ? ( c.b - c.r ) / wide + 2.0 : ( c.r - c.g ) / wide + 4.0;\n"
	"\tint first = int ( floor ( hue ) );\n"
	"\tfloat3 how = lerp ( post_grading_row ( 9 + first % 6 ).xyz, post_grading_row ( 9 + ( first + 1 ) % 6 ).xyz, smoothstep ( 0.0, 1.0, fract ( hue ) ) );\n"
	"\tfloat3 turned = abs ( fract ( ( hue + how.x + float3 ( 0.0, 4.0, 2.0 ) ) / 6.0 + 1.0 ) * 6.0 - 3.0 ) - 1.0;\n"
	"\tfloat3 made = low + wide * clamp ( turned, float3 ( 0.0 ), float3 ( 1.0 ) );\n"
	"\tmade = lerp ( float3 ( dot ( made, float3 ( 0.2126, 0.7152, 0.0722 ) ) ), made, how.y );\n"
	"\treturn clamp ( made * lerp ( 1.0, how.z, wide / high ), float3 ( 0.0 ), float3 ( 1.0 ) );\n"
	"}\n"
	"\n"
	"float3 post_tabled ( float3 c ) {\n"
	"\tfloat4 how = post_grading_row ( 8 );\n"
	"\tif ( how.y <= 0.0 )\n"
	"\t\treturn c;\n"
	"\tfloat3 least = float3 ( post_grading_row ( 0 ).w, post_grading_row ( 1 ).w, post_grading_row ( 2 ).w );\n"
	"\tfloat3 scale = float3 ( post_grading_row ( 3 ).w, post_grading_row ( 4 ).w, post_grading_row ( 5 ).w );\n"
	"\tfloat3 at = clamp ( ( c - least ) * scale, float3 ( 0.0 ), float3 ( 1.0 ) ) * ( how.z - 1.0 );\n"
	"\tfloat slice = min ( floor ( at.b ), how.z - 2.0 );\n"
	"\tfloat2 uv = float2 ( ( slice * how.z + at.r + 0.5 ) / ( how.z * how.z ), ( at.g + 0.5 ) / how.z );\n"
	"\tfloat3 near = sample_level ( post_table, post_filter, uv, 0.0 ).rgb;\n"
	"\tfloat3 far = sample_level ( post_table, post_filter, uv + float2 ( 1.0 / how.z, 0.0 ), 0.0 ).rgb;\n"
	"\treturn lerp ( c, lerp ( near, far, at.b - slice ), how.y );\n"
	"}\n"
	"\n"
	"float3 post_true_hue ( float3 c ) {\n"
	"\tfloat peak = max ( max ( c.r, c.g ), c.b );\n"
	"\tif ( peak < post_knobs.c.x )\n"
	"\t\treturn c;\n"
	"\tfloat d = 1.0 - post_knobs.c.x;\n"
	"\tfloat fresh = 1.0 - d * d / ( peak + d - post_knobs.c.x );\n"
	"\tfloat fade = 1.0 - 1.0 / ( post_knobs.c.y * ( peak - fresh ) + 1.0 );\n"
	"\tc = max ( c, float3 ( 0.0 ) ) * ( fresh / peak );\n"
	"\tfloat3 cones = float3 ( dot ( c, float3 ( 0.4122214708, 0.5363325363, 0.0514459929 ) ), dot ( c, float3 ( 0.2119034982, 0.6806995451, 0.1073969566 ) ), dot ( c, float3 ( 0.0883024619, 0.2817188376, 0.6299787005 ) ) );\n"
	"\tfloat3 roots = lerp ( pow ( cones, float3 ( 1.0 / 3.0 ) ), float3 ( pow ( fresh, 1.0 / 3.0 ) ), fade );\n"
	"\tcones = roots * roots * roots;\n"
	"\tc = float3 ( dot ( cones, float3 ( 4.0767416621, -3.3077115913, 0.2309699292 ) ), dot ( cones, float3 ( -1.2684380046, 2.6097574011, -0.3413193965 ) ), dot ( cones, float3 ( -0.0041960863, -0.7034186147, 1.7076147010 ) ) );\n"
	"\treturn c * min ( fresh / max ( max ( c.r, c.g ), c.b ), 1.0 );\n"
	"}\n"
	"\n"
	"float3 post_held ( float3 shown, int row ) {\n"
	"\tfloat3 best = shown;\n"
	"\tfloat closest = 100.0;\n"
	"\tint count = size ( post_palettes ).x;\n"
	"\tfor ( int k = 0; k < count; k++ ) {\n"
	"\t\tfloat4 one = load ( post_palettes, int2 ( k, row ), 0 );\n"
	"\t\tif ( one.a < 0.5 )\n"
	"\t\t\tbreak;\n"
	"\t\tfloat3 gap = one.rgb - shown;\n"
	"\t\tfloat far = dot ( gap * gap, float3 ( 3.0, 4.0, 2.0 ) );\n"
	"\t\tif ( far < closest ) {\n"
	"\t\t\tclosest = far;\n"
	"\t\t\tbest = one.rgb;\n"
	"\t\t}\n"
	"\t}\n"
	"\treturn best;\n"
	"}\n"
	"\n"
	"int post_mark ( float2 place ) {\n"
	"\tint2 wide = int2 ( size ( post_marks ) );\n"
	"\tint2 at = clamp ( int2 ( floor ( place * float2 ( wide ) ) ), int2 ( 0, 0 ), wide - int2 ( 1, 1 ) );\n"
	"\treturn int ( load ( post_marks, at, 0 ).r + 0.5 );\n"
	"}\n"
	"\n"
	"pixel float4 post_finish ( post_to_pixel from ) {\n"
	"\tfloat2 place = post_knobs.f.w > 0.5 ? lens_place ( from.uv ) : from.uv;\n"
	"\tfloat4 seen = sample ( post_source, post_filter, place );\n"
	"\tfloat3 raw = seen.rgb;\n"
	"\tfloat gain = post_knobs.a.x;\n"
	"\tint mark = post_mark ( place );\n"
	"\tbool texel = mark > 0;\n"
	"\tbool held = mark > 1;\n"
	"\tif ( post_knobs.d.w > 0.5 )\n"
	"\t\tgain = gain * exp2 ( load ( post_eye, int2 ( 0, 0 ), 0 ).r );\n"
	"\tif ( post_knobs.d.z > 0.0 && !texel ) {\n"
	"\t\tfloat2 t = post_knobs.d.xy;\n"
	"\t\tfloat m = post_luma ( raw );\n"
	"\t\tfloat up = post_luma ( sample ( post_source, post_filter, place + float2 ( 0.0, -t.y ) ).rgb );\n"
	"\t\tfloat down = post_luma ( sample ( post_source, post_filter, place + float2 ( 0.0, t.y ) ).rgb );\n"
	"\t\tfloat left = post_luma ( sample ( post_source, post_filter, place + float2 ( -t.x, 0.0 ) ).rgb );\n"
	"\t\tfloat right = post_luma ( sample ( post_source, post_filter, place + float2 ( t.x, 0.0 ) ).rgb );\n"
	"\t\tfloat high = max ( max ( max ( up, down ), max ( left, right ) ), m );\n"
	"\t\tfloat low = min ( min ( min ( up, down ), min ( left, right ) ), m );\n"
	"\t\tfloat range = high - low;\n"
	"\t\tif ( range > max ( 0.05, high * 0.12 ) ) {\n"
	"\t\t\tfloat up_left = post_luma ( sample ( post_source, post_filter, place + float2 ( -t.x, -t.y ) ).rgb );\n"
	"\t\t\tfloat up_right = post_luma ( sample ( post_source, post_filter, place + float2 ( t.x, -t.y ) ).rgb );\n"
	"\t\t\tfloat down_left = post_luma ( sample ( post_source, post_filter, place + float2 ( -t.x, t.y ) ).rgb );\n"
	"\t\t\tfloat down_right = post_luma ( sample ( post_source, post_filter, place + float2 ( t.x, t.y ) ).rgb );\n"
	"\t\t\tfloat rows = abs ( up + down - 2.0 * m ) * 2.0 + abs ( up_left + down_left - 2.0 * left ) + abs ( up_right + down_right - 2.0 * right );\n"
	"\t\t\tfloat columns = abs ( left + right - 2.0 * m ) * 2.0 + abs ( up_left + up_right - 2.0 * up ) + abs ( down_left + down_right - 2.0 * down );\n"
	"\t\t\tfloat2 across = float2 ( t.x, 0.0 );\n"
	"\t\t\tfloat2 along = float2 ( 0.0, t.y );\n"
	"\t\t\tfloat before = left;\n"
	"\t\t\tfloat after = right;\n"
	"\t\t\tif ( rows >= columns ) {\n"
	"\t\t\t\tacross = float2 ( 0.0, t.y );\n"
	"\t\t\t\talong = float2 ( t.x, 0.0 );\n"
	"\t\t\t\tbefore = up;\n"
	"\t\t\t\tafter = down;\n"
	"\t\t\t}\n"
	"\t\t\tfloat other = after;\n"
	"\t\t\tif ( abs ( before - m ) >= abs ( after - m ) ) {\n"
	"\t\t\t\tacross = across * -1.0;\n"
	"\t\t\t\tother = before;\n"
	"\t\t\t}\n"
	"\t\t\tfloat edge = ( m + other ) * 0.5;\n"
	"\t\t\tfloat enough = abs ( other - m ) * 0.25;\n"
	"\t\t\tfloat2 start = place + across * 0.5;\n"
	"\t\t\tfloat2 back = start - along;\n"
	"\t\t\tfloat2 ahead = start + along;\n"
	"\t\t\tfloat end_back = post_luma ( sample ( post_source, post_filter, back ).rgb ) - edge;\n"
	"\t\t\tfloat end_ahead = post_luma ( sample ( post_source, post_filter, ahead ).rgb ) - edge;\n"
	"\t\t\tbool back_done = abs ( end_back ) >= enough;\n"
	"\t\t\tbool ahead_done = abs ( end_ahead ) >= enough;\n"
	"\t\t\tfor ( int i = 0; i < 10; i++ ) {\n"
	"\t\t\t\tfloat stride = i < 4 ? 1.0 : ( i < 7 ? 2.0 : 4.0 );\n"
	"\t\t\t\tif ( !back_done ) {\n"
	"\t\t\t\t\tback = back - along * stride;\n"
	"\t\t\t\t\tend_back = post_luma ( sample ( post_source, post_filter, back ).rgb ) - edge;\n"
	"\t\t\t\t\tback_done = abs ( end_back ) >= enough;\n"
	"\t\t\t\t}\n"
	"\t\t\t\tif ( !ahead_done ) {\n"
	"\t\t\t\t\tahead = ahead + along * stride;\n"
	"\t\t\t\t\tend_ahead = post_luma ( sample ( post_source, post_filter, ahead ).rgb ) - edge;\n"
	"\t\t\t\t\tahead_done = abs ( end_ahead ) >= enough;\n"
	"\t\t\t\t}\n"
	"\t\t\t}\n"
	"\t\t\tfloat reach = dot ( along, along );\n"
	"\t\t\tfloat to_back = dot ( place - back, along ) / reach;\n"
	"\t\t\tfloat to_ahead = dot ( ahead - place, along ) / reach;\n"
	"\t\t\tfloat end_near = to_back < to_ahead ? end_back : end_ahead;\n"
	"\t\t\tfloat blend = 0.0;\n"
	"\t\t\tif ( end_near * ( m - edge ) < 0.0 )\n"
	"\t\t\t\tblend = 0.5 - min ( to_back, to_ahead ) / ( to_back + to_ahead );\n"
	"\t\t\tfloat average = ( 2.0 * ( up + down + left + right ) + up_left + up_right + down_left + down_right ) / 12.0;\n"
	"\t\t\tfloat part = smoothstep ( 0.0, 1.0, clamp ( abs ( average - m ) / range, 0.0, 1.0 ) );\n"
	"\t\t\tblend = max ( blend, part * part * 0.75 ) * post_knobs.d.z;\n"
	"\t\t\tfloat3 next = sample ( post_source, post_filter, place + across ).rgb;\n"
	"\t\t\tif ( post_mark ( place + across ) > 0 )\n"
	"\t\t\t\tblend = 0.0;\n"
	"\t\t\tfloat own_share = ( 1.0 - blend ) / ( 1.0 + max ( max ( raw.r, raw.g ), raw.b ) * gain );\n"
	"\t\t\tfloat next_share = blend / ( 1.0 + max ( max ( next.r, next.g ), next.b ) * gain );\n"
	"\t\t\traw = ( raw * own_share + next * next_share ) / ( own_share + next_share );\n"
	"\t\t}\n"
	"\t}\n"
	"\tif ( post_knobs.h.x > 0.0 && !texel ) {\n"
	"\t\tfloat3 up = sample ( post_source, post_filter, place + float2 ( 0.0, -post_knobs.d.y ) ).rgb;\n"
	"\t\tfloat3 down = sample ( post_source, post_filter, place + float2 ( 0.0, post_knobs.d.y ) ).rgb;\n"
	"\t\tfloat3 left = sample ( post_source, post_filter, place + float2 ( -post_knobs.d.x, 0.0 ) ).rgb;\n"
	"\t\tfloat3 right = sample ( post_source, post_filter, place + float2 ( post_knobs.d.x, 0.0 ) ).rgb;\n"
	"\t\tfloat3 low = min ( min ( min ( up, down ), min ( left, right ) ), raw );\n"
	"\t\tfloat3 high = max ( max ( max ( up, down ), max ( left, right ) ), raw );\n"
	"\t\traw = clamp ( raw + ( raw * 4.0 - up - down - left - right ) * post_knobs.h.x * 0.25, low, high );\n"
	"\t}\n"
	"\tif ( post_knobs.f.z > 0.0 && !held )\n"
	"\t\traw = lens_fringe ( place, seen.rgb, raw );\n"
	"\tif ( post_knobs.c.z + post_knobs.c.w > 0.0 && !held ) {\n"
	"\t\tfloat own = log2 ( max ( dot ( raw, float3 ( 0.2126, 0.7152, 0.0722 ) ), 0.0009765625 ) );\n"
	"\t\tint2 wide = int2 ( size ( post_around ) );\n"
	"\t\tfloat2 at = place * float2 ( wide ) - float2 ( 0.5 );\n"
	"\t\tfloat2 first = floor ( at );\n"
	"\t\tfloat2 part = at - first;\n"
	"\t\tfloat around = own * 0.001;\n"
	"\t\tfloat total = 0.001;\n"
	"\t\tfor ( int i = 0; i < 4; i++ ) {\n"
	"\t\t\tint2 step_to = int2 ( i % 2, i / 2 );\n"
	"\t\t\tfloat near = load ( post_around, clamp ( int2 ( first ) + step_to, int2 ( 0 ), wide - int2 ( 1 ) ), 0 ).r;\n"
	"\t\t\tfloat share = ( step_to.x == 1 ? part.x : 1.0 - part.x ) * ( step_to.y == 1 ? part.y : 1.0 - part.y ) * exp ( ( near - own ) * ( own - near ) );\n"
	"\t\t\taround += near * share;\n"
	"\t\t\ttotal += share;\n"
	"\t\t}\n"
	"\t\tfloat stops = around / total + log2 ( gain / 0.18 );\n"
	"\t\tgain = gain * exp2 ( clamp ( -stops, 0.0, 4.0 ) * post_knobs.c.z - clamp ( stops, 0.0, 4.0 ) * post_knobs.c.w );\n"
	"\t}\n"
	"\tfloat3 c = raw * gain;\n"
	"\tif ( post_knobs.a.y > 0 && !held )\n"
	"\t\tc += sample ( post_glow, post_filter, place ).rgb * post_knobs.a.y * ( post_knobs.e.rgb + sample ( post_dirt, post_filter, from.uv ).rgb * post_knobs.e.w );\n"
	"\tif ( post_knobs.b.w > 0.5 )\n"
	"\t\tc = max ( float3 ( dot ( post_grading_row ( 0 ).rgb, c ), dot ( post_grading_row ( 1 ).rgb, c ), dot ( post_grading_row ( 2 ).rgb, c ) ), float3 ( 0.0 ) );\n"
	"\tif ( post_knobs.a.z > 2.5 ) {\n"
	"\t\tc = post_true_hue ( c );\n"
	"\t} else if ( post_knobs.a.z > 1.5 ) {\n"
	"\t\tc = max ( c, float3 ( 0.0 ) );\n"
	"\t\tc = ( c * ( c * 2.51 + 0.03 ) ) / ( c * ( c * 2.43 + 0.59 ) + 0.14 );\n"
	"\t} else if ( post_knobs.a.z > 0.5 ) {\n"
	"\t\tfloat low = min ( min ( c.r, c.g ), c.b );\n"
	"\t\tfloat offset = low < 0.08 ? low - 6.25 * low * low : 0.04;\n"
	"\t\tc = c - float3 ( offset );\n"
	"\t\tfloat peak = max ( max ( c.r, c.g ), c.b );\n"
	"\t\tif ( peak >= post_knobs.c.x ) {\n"
	"\t\t\tfloat d = 1.0 - post_knobs.c.x;\n"
	"\t\t\tfloat fresh = 1.0 - d * d / ( peak + d - post_knobs.c.x );\n"
	"\t\t\tc = c * ( fresh / peak );\n"
	"\t\t\tfloat g = 1.0 - 1.0 / ( post_knobs.c.y * ( peak - fresh ) + 1.0 );\n"
	"\t\t\tc = lerp ( c, float3 ( fresh ), g );\n"
	"\t\t}\n"
	"\t}\n"
	"\tc = post_shown ( c );\n"
	"\tif ( post_knobs.b.w > 0.5 )\n"
	"\t\tc = post_hues ( post_wheels ( c ) );\n"
	"\tif ( post_knobs.b.z > 0.5 ) {\n"
	"\t\tfloat luma = dot ( c, float3 ( 0.2126, 0.7152, 0.0722 ) );\n"
	"\t\tc = lerp ( float3 ( luma ), c, post_knobs.b.x );\n"
	"\t\tc = ( c - float3 ( 0.5 ) ) * post_knobs.b.y + float3 ( 0.5 );\n"
	"\t}\n"
	"\tif ( post_knobs.b.w > 0.5 )\n"
	"\t\tc = post_tabled ( c );\n"
	"\tif ( held )\n"
	"\t\treturn float4 ( post_held ( clamp ( c, float3 ( 0.0 ), float3 ( 1.0 ) ), mark - 2 ), 1 );\n"
	"\tif ( post_knobs.a.w > 0.0 ) {\n"
	"\t\tfloat2 off = from.uv - float2 ( 0.5 );\n"
	"\t\tc = c * ( 1.0 - post_knobs.a.w * smoothstep ( 0.1, 0.5, dot ( off, off ) ) );\n"
	"\t}\n"
	"\tif ( post_knobs.h.y > 0.0 )\n"
	"\t\tc = graining_laid ( c, from.position.xy );\n"
	"\treturn float4 ( clamp ( c, float3 ( 0.0 ), float3 ( 1.0 ) ), clamp ( seen.a, 0.0, 1.0 ) );\n"
	"}\n"
	"\n"
	"pixel float4 post_over ( post_to_pixel from ) {\n"
	"\tfloat4 seen = sample ( post_source, post_filter, from.uv );\n"
	"\treturn float4 ( post_shown ( seen.rgb / max ( seen.a, 0.0001 ) ), clamp ( seen.a, 0.0, 1.0 ) );\n"
	"}";

bool graphics::post_begin ( post_drawer& drawer, gpu::device on, gpu::format light, gpu::format picture ) {

	drawer = post_drawer ( );
	drawer.on = on;
	drawer.light = light;

	shade::result vertex_code;
	shade::result down_code;
	shade::result up_code;
	shade::result finish_code;
	shade::result over_code;
	shade::result meter_code;
	shade::result settle_code;
	shade::result spread_code;
	shade::result steady_code;
	stock::text source = stock::text ( stock::writer ( ).add ( post_shader_head ).add ( lens_shader_source ).add ( graining_shader_source ).add ( post_shader_source ).add ( exposure_shader_source ).add ( lensing_shader_source ).add ( steadying_shader_source ).add ( focusing_shader_source ).add ( glows_shader_source ).add ( fogs_share_source ).add ( softening_shader_source ).add ( spreading_shader_source ).add ( streaks_shader_source ).add ( enlarging_shader_source ).get ( ) );
	const char* names [ 9 ] = { "post_vertex", "post_down", "post_up", "post_finish", "post_over", "exposure_meter", "exposure_settle", "exposure_spread", "steadying_mix" };
	shade::result* codes [ 9 ] = { &vertex_code, &down_code, &up_code, &finish_code, &over_code, &meter_code, &settle_code, &spread_code, &steady_code };

	for ( int32_t i = 0; i < 9; i++ )
		if ( !shaders_compile ( source.get ( ), names [ i ], *codes [ i ], drawer.problem ) )
			return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &finish_code.reflect };
	gpu::sampler_desc filter;
	gpu::texture_desc blank;

	drawer.vertex = shaders_make ( on, vertex_code );
	drawer.down = shaders_make ( on, down_code );
	drawer.up = shaders_make ( on, up_code );
	drawer.finish = shaders_make ( on, finish_code );
	drawer.over = shaders_make ( on, over_code );
	drawer.meter = shaders_make ( on, meter_code );
	drawer.settle = shaders_make ( on, settle_code );
	drawer.spread = shaders_make ( on, spread_code );
	drawer.steady = shaders_make ( on, steady_code );
	drawer.bindings [ 0 ] = shaders_binding ( finish_code.reflect, "post_source" );
	drawer.bindings [ 1 ] = shaders_binding ( finish_code.reflect, "post_glow" );
	drawer.bindings [ 2 ] = shaders_binding ( finish_code.reflect, "post_eye" );
	drawer.bindings [ 3 ] = shaders_binding ( finish_code.reflect, "post_around" );
	drawer.bindings [ 4 ] = shaders_binding ( finish_code.reflect, "post_grading" );
	drawer.bindings [ 5 ] = shaders_binding ( finish_code.reflect, "post_table" );
	drawer.bindings [ 6 ] = shaders_binding ( finish_code.reflect, "post_dirt" );
	drawer.bindings [ 7 ] = shaders_binding ( finish_code.reflect, "post_palettes" );
	drawer.bindings [ POST_MARKS ] = shaders_binding ( finish_code.reflect, "post_marks" );
	drawer.filter_binding = shaders_binding ( finish_code.reflect, "post_filter" );
	filter.larger = gpu::filter::LINEAR;
	filter.smaller = gpu::filter::LINEAR;
	filter.between_mips = gpu::filter::NEAREST;
	filter.u = gpu::address::CLAMP;
	filter.v = gpu::address::CLAMP;
	filter.name = "post";
	drawer.filter = gpu::sampler_make ( on, filter );
	blank.width = 1;
	blank.height = 1;
	blank.pixels = gpu::format::RGBA8_UNORM;
	blank.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
	blank.name = "post black";
	drawer.black = gpu::texture_make ( on, blank );

	if ( !drawer.black.value || !shaders_layouts ( on, stages, 2, drawer.layouts ) || !drawer.vertex.value || !drawer.down.value || !drawer.up.value || !drawer.finish.value || !drawer.over.value || !drawer.meter.value || !drawer.settle.value || !drawer.spread.value || !drawer.steady.value || !drawer.filter.value ) {

		drawer.problem = stock::text ( "the post shaders, layouts or sampler could not be made" );

		return false;

	}

	drawer.down_pipeline = post_pipeline ( drawer, drawer.down, light, gpu::blend_desc ( ), "bloom down" );
	drawer.up_pipeline = post_pipeline ( drawer, drawer.up, light, gpu::blend_add ( ), "bloom up" );
	drawer.finish_pipeline = post_pipeline ( drawer, drawer.finish, picture, gpu::blend_desc ( ), "post finish" );
	drawer.over_pipeline = post_pipeline ( drawer, drawer.over, picture, gpu::blend_alpha ( ), "post over" );
	drawer.meter_pipeline = post_pipeline ( drawer, drawer.meter, gpu::format::R32_FLOAT, gpu::blend_desc ( ), "exposure meter" );
	drawer.settle_pipeline = post_pipeline ( drawer, drawer.settle, gpu::format::R32_FLOAT, gpu::blend_desc ( ), "exposure settle" );
	drawer.spread_pipeline = post_pipeline ( drawer, drawer.spread, gpu::format::R32_FLOAT, gpu::blend_desc ( ), "exposure spread" );
	drawer.steady_pipeline = post_pipeline ( drawer, drawer.steady, light, gpu::blend_desc ( ), "steady" );

	if ( !drawer.down_pipeline.value || !drawer.up_pipeline.value || !drawer.finish_pipeline.value || !drawer.over_pipeline.value || !drawer.meter_pipeline.value || !drawer.settle_pipeline.value || !drawer.spread_pipeline.value || !drawer.steady_pipeline.value ) {

		drawer.problem = stock::text ( "the post pipelines could not be made" );

		return false;

	}

	return focusing_begin ( drawer, source.get ( ) ) && glows_begin ( drawer, source.get ( ) ) && softening_begin ( drawer, source.get ( ) ) && lensing_begin ( drawer, source.get ( ) ) && spreading_begin ( drawer, source.get ( ) ) && streaks_post_begin ( drawer, source.get ( ) ) && enlarging_begin ( drawer, source.get ( ), picture );

}

gpu::pipeline_desc graphics::post_desc ( const post_drawer& drawer, gpu::shader pixel, gpu::format into, const gpu::blend_desc& blend, const char* name ) {

	gpu::pipeline_desc desc;

	desc.vertex = drawer.vertex;
	desc.pixel = pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = drawer.layouts [ i ];

	desc.draw_data_size = POST_KNOBS * 4;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = into;
	desc.blends [ 0 ] = blend;
	desc.color_count = 1;
	desc.name = name;

	return desc;

}

gpu::pipeline graphics::post_pipeline ( post_drawer& drawer, gpu::shader pixel, gpu::format into, const gpu::blend_desc& blend, const char* name ) {

	return gpu::pipeline_make ( drawer.on, post_desc ( drawer, pixel, into, blend, name ) );

}

void graphics::post_end ( post_drawer& drawer ) {

	focusing_end ( drawer );
	glows_end ( drawer );
	softening_end ( drawer );
	lensing_end ( drawer );
	spreading_end ( drawer );
	streaks_post_end ( drawer );
	enlarging_end ( drawer );

	for ( const post_set& one : drawer.sets )
		gpu::bind_set_destroy ( drawer.on, one.set );

	gpu::pipeline_destroy ( drawer.on, drawer.down_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.up_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.finish_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.over_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.meter_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.settle_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.spread_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.steady_pipeline );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.down );
	gpu::shader_destroy ( drawer.on, drawer.up );
	gpu::shader_destroy ( drawer.on, drawer.finish );
	gpu::shader_destroy ( drawer.on, drawer.over );
	gpu::shader_destroy ( drawer.on, drawer.meter );
	gpu::shader_destroy ( drawer.on, drawer.settle );
	gpu::shader_destroy ( drawer.on, drawer.spread );
	gpu::shader_destroy ( drawer.on, drawer.steady );

	for ( int32_t i = 0; i < 4; i++ )
		gpu::bind_layout_destroy ( drawer.on, drawer.layouts [ i ] );

	gpu::texture_destroy ( drawer.on, drawer.black );
	gpu::sampler_destroy ( drawer.on, drawer.filter );
	drawer = post_drawer ( );

}

bool graphics::post_chain_make ( post_drawer& drawer, post_chain& chain, int32_t width, int32_t height ) {

	int32_t wide = stock::max ( width / 2, 1 );
	int32_t high = stock::max ( height / 2, 1 );

	if ( chain.count > 0 && chain.widths [ 0 ] == wide && chain.heights [ 0 ] == high )
		return true;

	post_chain_drop ( drawer, chain );

	for ( int32_t i = 0; i < POST_BLOOM_LEVELS; i++ ) {

		gpu::texture_desc level;

		level.width = wide;
		level.height = high;
		level.pixels = drawer.light;
		level.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
		level.name = "bloom";
		chain.levels [ i ] = gpu::texture_make ( drawer.on, level );
		chain.widths [ i ] = wide;
		chain.heights [ i ] = high;

		if ( !chain.levels [ i ].value ) {

			post_chain_drop ( drawer, chain );

			return false;

		}

		chain.count = i + 1;

		if ( wide == 1 && high == 1 )
			break;

		wide = stock::max ( wide / 2, 1 );
		high = stock::max ( high / 2, 1 );

	}

	return true;

}

void graphics::post_chain_drop ( post_drawer& drawer, post_chain& chain ) {

	for ( int32_t i = 0; i < chain.count; i++ )
		gpu::texture_destroy ( drawer.on, chain.levels [ i ] );

	chain = post_chain ( );

}

gpu::bind_set graphics::post_set_for ( post_drawer& drawer, const gpu::texture* pictures ) {

	uint32_t wanted [ POST_PICTURES ] = { };

	for ( int32_t i = 0; i < POST_PICTURES; i++ )
		wanted [ i ] = pictures [ i ].value ? pictures [ i ].value : i == POST_MARKS ? drawer.black.value : pictures [ 0 ].value;

	for ( const post_set& one : drawer.sets )
		if ( stock::bytes_equal ( one.pictures, wanted, sizeof ( wanted ) ) )
			return one.set;

	if ( drawer.sets.count ( ) >= POST_SETS_MOST ) {

		for ( const post_set& one : drawer.sets )
			gpu::bind_set_destroy ( drawer.on, one.set );

		drawer.sets.clear ( );

	}

	gpu::bind_item items [ POST_PICTURES + 1 ];
	post_set made;

	for ( int32_t i = 0; i < POST_PICTURES; i++ ) {

		items [ i ].slot = drawer.bindings [ i ];
		items [ i ].picture = gpu::texture_view ( drawer.on, gpu::texture { wanted [ i ] } );
		made.pictures [ i ] = wanted [ i ];

	}

	items [ POST_PICTURES ].slot = drawer.filter_binding;
	items [ POST_PICTURES ].filter = drawer.filter;
	made.set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 2 ], items, POST_PICTURES + 1 );

	if ( made.set.value )
		drawer.sets.push ( made );

	return made.set;

}

bool graphics::post_black ( post_drawer& drawer, gpu::commands list ) {

	const uint8_t black [ 4 ] = { };

	if ( !drawer.black_filled )
		drawer.black_filled = gpu::upload_to_texture ( list, drawer.black, 0, 0, black, 4 );

	return drawer.black_filled;

}

bool graphics::post_fill ( post_drawer& drawer, gpu::commands list, gpu::pipeline pipeline, int32_t width, int32_t height, const gpu::texture* pictures, const float* knobs ) {

	gpu::bind_set set = post_set_for ( drawer, pictures );

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( width ), static_cast < float > ( height ) );
	gpu::scissor_set ( list, 0, 0, width, height );
	drawer.passes++;

	return set.value && gpu::pipeline_set ( list, pipeline ) && gpu::draw_data ( list, knobs, POST_KNOBS * 4 ) && gpu::bind_set_use ( list, 2, set ) && gpu::draw ( list, 3 );

}

bool graphics::post_pass ( post_drawer& drawer, gpu::commands list, gpu::pipeline pipeline, gpu::texture into, int32_t width, int32_t height, bool keep, const gpu::texture* pictures, const float* knobs, const char* name ) {

	gpu::pass_desc pass;

	if ( !post_black ( drawer, list ) )
		return false;

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, into );
	pass.colors [ 0 ].load = keep ? gpu::load_choice::LOAD : gpu::load_choice::CLEAR;
	pass.color_count = 1;
	pass.width = width;
	pass.height = height;
	pass.name = name;

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	bool fine = post_fill ( drawer, list, pipeline, width, height, pictures, knobs );

	gpu::pass_end ( list );

	return fine;

}

void graphics::post_bright_knobs ( const post_settings& settings, gpu::texture eye, float* out ) {

	out [ 2 ] = stock::max ( settings.bloom_threshold, 0.0f );
	out [ 4 ] = stock::exp2 ( settings.exposure );
	out [ 5 ] = POST_GLOW_MOST;
	out [ 6 ] = eye.value ? 1.0f : 0.0f;

}

bool graphics::post_bloom ( post_drawer& drawer, gpu::commands list, gpu::texture light, gpu::texture eye, int32_t width, int32_t height, post_chain& chain, const post_settings& settings ) {

	tools::mark_scope marked ( "bloom", tools::mark_group::PASS );

	if ( !post_chain_make ( drawer, chain, width, height ) )
		return false;

	float knobs [ POST_KNOBS ] = { };

	knobs [ 0 ] = 1.0f / static_cast < float > ( stock::max ( width, 1 ) );
	knobs [ 1 ] = 1.0f / static_cast < float > ( stock::max ( height, 1 ) );
	knobs [ 3 ] = 1.0f;
	post_bright_knobs ( settings, eye, knobs );

	const gpu::texture first [ POST_PICTURES ] = { light, { }, eye };
	bool fine = post_pass ( drawer, list, drawer.down_pipeline, chain.levels [ 0 ], chain.widths [ 0 ], chain.heights [ 0 ], false, first, knobs, "bloom down" );

	knobs [ 3 ] = 0.0f;

	for ( int32_t i = 1; fine && i < chain.count; i++ ) {

		knobs [ 0 ] = 1.0f / static_cast < float > ( chain.widths [ i - 1 ] );
		knobs [ 1 ] = 1.0f / static_cast < float > ( chain.heights [ i - 1 ] );

		const gpu::texture finer [ POST_PICTURES ] = { chain.levels [ i - 1 ] };

		fine = post_pass ( drawer, list, drawer.down_pipeline, chain.levels [ i ], chain.widths [ i ], chain.heights [ i ], false, finer, knobs, "bloom down" );

	}

	for ( int32_t i = chain.count - 1; fine && i > 0; i-- ) {

		knobs [ 0 ] = 1.0f / static_cast < float > ( chain.widths [ i ] );
		knobs [ 1 ] = 1.0f / static_cast < float > ( chain.heights [ i ] );
		knobs [ 2 ] = post_bloom_step ( settings );

		const gpu::texture coarser [ POST_PICTURES ] = { chain.levels [ i ] };

		fine = post_pass ( drawer, list, drawer.up_pipeline, chain.levels [ i - 1 ], chain.widths [ i - 1 ], chain.heights [ i - 1 ], true, coarser, knobs, "bloom up" );

	}

	return fine;

}

float graphics::post_bloom_step ( const post_settings& settings ) {

	float spread = stock::clamp ( settings.bloom_spread, 0.05f, 0.95f );

	return spread / ( 1.0f - spread );

}

void graphics::post_finish_knobs ( const post_settings& settings, float* out ) {

	float step = post_bloom_step ( settings );
	float level = 1.0f;
	float glow = 0.0f;

	for ( int32_t i = 0; i < POST_KNOBS; i++ )
		out [ i ] = 0.0f;

	for ( int32_t i = 0; i < POST_BLOOM_LEVELS; i++ ) {

		glow += level;
		level *= step;

	}

	out [ 0 ] = stock::exp2 ( settings.exposure );
	out [ 1 ] = stock::max ( settings.bloom, 0.0f ) / glow;
	out [ 2 ] = static_cast < float > ( settings.tone );
	out [ 3 ] = stock::clamp ( settings.vignette, 0.0f, 1.0f );
	out [ 4 ] = stock::max ( settings.saturation, 0.0f );
	out [ 5 ] = stock::max ( settings.contrast, 0.0f );
	out [ 6 ] = settings.saturation != 1.0f || settings.contrast != 1.0f ? 1.0f : 0.0f;
	out [ 7 ] = settings.grading.on ? 1.0f : 0.0f;
	out [ 8 ] = POST_NEUTRAL_START;
	out [ 9 ] = POST_NEUTRAL_FADE;
	out [ 10 ] = stock::clamp ( settings.eye.shadows, 0.0f, 1.0f );
	out [ 11 ] = stock::clamp ( settings.eye.highlights, 0.0f, 1.0f );
	out [ 14 ] = stock::clamp ( settings.smoothing, 0.0f, 1.0f );
	out [ 16 ] = settings.bloom_tint [ 0 ];
	out [ 17 ] = settings.bloom_tint [ 1 ];
	out [ 18 ] = settings.bloom_tint [ 2 ];
	out [ 28 ] = stock::clamp ( settings.sharpness, 0.0f, 1.0f );

}

bool graphics::post_finish ( post_drawer& drawer, gpu::commands list, const post_light& from, gpu::texture picture, int32_t width, int32_t height, double time, const post_settings& settings ) {

	tools::mark_scope marked ( "post finish", tools::mark_group::PASS );
	float knobs [ POST_KNOBS ] = { };

	post_finish_knobs ( settings, knobs );
	graining_knobs ( settings, height, time, knobs + 29 );
	knobs [ 12 ] = 1.0f / static_cast < float > ( stock::max ( width, 1 ) );
	knobs [ 13 ] = 1.0f / static_cast < float > ( stock::max ( height, 1 ) );

	knobs [ 1 ] = from.shaped ? stock::max ( settings.bloom, 0.0f ) : knobs [ 1 ];
	knobs [ 15 ] = from.eye.value ? 1.0f : 0.0f;
	knobs [ 19 ] = from.dirt.value ? stock::max ( settings.dirt_strength, 0.0f ) : 0.0f;
	lens_knobs ( settings.lens, static_cast < float > ( width ) / static_cast < float > ( stock::max ( height, 1 ) ), knobs + 20 );

	const gpu::texture pictures [ POST_PICTURES ] = { from.light, from.glow, from.eye, from.around, from.grading, from.table, from.dirt, from.palettes, from.marks };

	return post_pass ( drawer, list, drawer.finish_pipeline, picture, width, height, false, pictures, knobs, "post finish" );

}

bool graphics::post_over ( post_drawer& drawer, gpu::commands list, gpu::texture handles, gpu::texture picture, int32_t width, int32_t height ) {

	const gpu::texture pictures [ POST_PICTURES ] = { handles };
	float knobs [ POST_KNOBS ] = { };

	return post_pass ( drawer, list, drawer.over_pipeline, picture, width, height, true, pictures, knobs, "post over" );

}

void graphics::post_true_hue ( float* color ) {

	float peak = stock::max ( stock::max ( color [ 0 ], color [ 1 ] ), color [ 2 ] );

	if ( peak < POST_NEUTRAL_START )
		return;

	float d = 1.0f - POST_NEUTRAL_START;
	float fresh = 1.0f - d * d / ( peak + d - POST_NEUTRAL_START );
	float fade = 1.0f - 1.0f / ( POST_NEUTRAL_FADE * ( peak - fresh ) + 1.0f );
	float r = stock::max ( color [ 0 ], 0.0f ) * fresh / peak;
	float g = stock::max ( color [ 1 ], 0.0f ) * fresh / peak;
	float b = stock::max ( color [ 2 ], 0.0f ) * fresh / peak;
	float white = stock::cbrt ( fresh );
	float cones [ 3 ] = { 0.4122214708f * r + 0.5363325363f * g + 0.0514459929f * b, 0.2119034982f * r + 0.6806995451f * g + 0.1073969566f * b, 0.0883024619f * r + 0.2817188376f * g + 0.6299787005f * b };

	for ( float& cone : cones ) {

		float root = stock::cbrt ( cone );

		root += ( white - root ) * fade;
		cone = root * root * root;

	}

	color [ 0 ] = 4.0767416621f * cones [ 0 ] - 3.3077115913f * cones [ 1 ] + 0.2309699292f * cones [ 2 ];
	color [ 1 ] = -1.2684380046f * cones [ 0 ] + 2.6097574011f * cones [ 1 ] - 0.3413193965f * cones [ 2 ];
	color [ 2 ] = -0.0041960863f * cones [ 0 ] - 0.7034186147f * cones [ 1 ] + 1.7076147010f * cones [ 2 ];

	float over = stock::max ( stock::max ( color [ 0 ], color [ 1 ] ), color [ 2 ] ) / fresh;

	for ( int32_t i = 0; over > 1.0f && i < 3; i++ )
		color [ i ] /= over;

}
void graphics::post_tone ( int32_t tone, const float* in, float* out ) {

	float c [ 3 ] = { in [ 0 ], in [ 1 ], in [ 2 ] };

	if ( tone == POST_TONE_FILMIC ) {

		for ( int32_t i = 0; i < 3; i++ ) {

			float x = stock::max ( c [ i ], 0.0f );

			c [ i ] = ( x * ( x * 2.51f + 0.03f ) ) / ( x * ( x * 2.43f + 0.59f ) + 0.14f );

		}

	} else if ( tone == POST_TONE_TRUE_HUE ) {

		post_true_hue ( c );

	} else if ( tone == POST_TONE_NEUTRAL ) {

		float low = stock::min ( stock::min ( c [ 0 ], c [ 1 ] ), c [ 2 ] );
		float offset = low < 0.08f ? low - 6.25f * low * low : 0.04f;

		for ( int32_t i = 0; i < 3; i++ )
			c [ i ] -= offset;

		float peak = stock::max ( stock::max ( c [ 0 ], c [ 1 ] ), c [ 2 ] );

		if ( peak >= POST_NEUTRAL_START ) {

			float d = 1.0f - POST_NEUTRAL_START;
			float fresh = 1.0f - d * d / ( peak + d - POST_NEUTRAL_START );
			float g = 1.0f - 1.0f / ( POST_NEUTRAL_FADE * ( peak - fresh ) + 1.0f );

			for ( int32_t i = 0; i < 3; i++ ) {

				c [ i ] *= fresh / peak;
				c [ i ] += ( fresh - c [ i ] ) * g;

			}

		}

	}

	for ( int32_t i = 0; i < 3; i++ )
		out [ i ] = stock::clamp ( c [ i ], 0.0f, 1.0f );

}

bool graphics::post_plain ( const post_settings& settings ) {

	return settings.exposure == 0.0f && settings.tone == POST_TONE_NONE && !( settings.bloom > 0.0f ) && settings.vignette == 0.0f && settings.saturation == 1.0f && settings.contrast == 1.0f && !settings.eye.automatic && settings.eye.shadows == 0.0f && settings.eye.highlights == 0.0f && !settings.grading.on && settings.sharpness == 0.0f && settings.grain == 0.0f && lens_plain ( settings.lens );

}