#include "graphics/lens/lens.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

constinit const char* const graphics::lens_shader_source =
	"float2 lens_place ( float2 uv ) {\n"
	"\tfloat4 lens = post_knobs.f;\n"
	"\tfloat4 shape = post_knobs.g;\n"
	"\tfloat2 at = uv * 2.0 - float2 ( 1.0 );\n"
	"\tif ( lens.y > 0.0 ) {\n"
	"\t\tfloat2 plane = float2 ( at.x * shape.y, at.y * shape.y / shape.x ) * shape.z;\n"
	"\t\tfloat k = plane.x * plane.x / ( ( lens.y + 1.0 ) * ( lens.y + 1.0 ) );\n"
	"\t\tfloat turned = ( sqrt ( max ( k * k * lens.y * lens.y - ( k + 1.0 ) * ( k * lens.y * lens.y - 1.0 ), 0.0 ) ) - k * lens.y ) / ( k + 1.0 );\n"
	"\t\tfloat across = ( lens.y + turned ) / ( lens.y + 1.0 );\n"
	"\t\tfloat2 straight = float2 ( plane.x, plane.y ) * ( across / turned );\n"
	"\t\tat = float2 ( straight.x / shape.y, straight.y * shape.x / shape.y );\n"
	"\t}\n"
	"\tfloat2 round = float2 ( at.x * shape.x, at.y );\n"
	"\tfloat far = dot ( round, round ) / ( shape.x * shape.x + 1.0 );\n"
	"\tat = at * ( ( 1.0 + lens.x * far ) / ( 1.0 + max ( lens.x, 0.0 ) ) );\n"
	"\treturn at * 0.5 + float2 ( 0.5 );\n"
	"}\n"
	"\n"
	"float3 lens_fringe ( float2 uv, float3 center, float3 smoothed ) {\n"
	"\tfloat2 at = uv * 2.0 - float2 ( 1.0 );\n"
	"\tfloat2 toward = at * ( dot ( at, at ) * post_knobs.f.z );\n"
	"\tfloat3 sum = float3 ( 0.0 );\n"
	"\tfloat3 total = float3 ( 0.0 );\n"
	"\tfor ( int i = 0; i < 8; i++ ) {\n"
	"\t\tfloat t = ( float ( i ) - 3.5 ) / 3.5;\n"
	"\t\tfloat3 share = float3 ( max ( -t, 0.0 ), 1.0 - abs ( t ), max ( t, 0.0 ) );\n"
	"\t\tsum += sample_level ( post_source, post_filter, uv + toward * t, 0.0 ).rgb * share;\n"
	"\t\ttotal += share;\n"
	"\t}\n"
	"\tfloat3 parted = sum / total;\n"
	"\treturn smoothed * min ( parted / max ( center, float3 ( 0.000001 ) ), float3 ( 1.0 ) ) + max ( parted - center, float3 ( 0.0 ) );\n"
	"}\n"
	"\n";

bool graphics::lens_plain ( const lens_settings& settings ) {

	return settings.bend == 0.0f && !( settings.wide > 0.0f && settings.half_high > 0.0f ) && !( settings.fringe > 0.0f );

}

void graphics::lens_knobs ( const lens_settings& settings, float aspect, float* out ) {

	float side = settings.half_high * aspect;
	float turned = stock::cos ( stock::atan ( side ) );

	out [ 0 ] = settings.bend * 0.5f;
	out [ 1 ] = settings.half_high > 0.0f ? settings.wide : 0.0f;
	out [ 2 ] = settings.fringe * 0.01f;
	out [ 3 ] = lens_plain ( settings ) ? 0.0f : 1.0f;
	out [ 4 ] = aspect;
	out [ 5 ] = side;
	out [ 6 ] = ( out [ 1 ] + 1.0f ) * turned / ( out [ 1 ] + turned );

}