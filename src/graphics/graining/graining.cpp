#include "graphics/graining/graining.h"
#include "stock/math/scalar/scalar.h"

constinit const char* const graphics::graining_shader_source =
	"float graining_speck ( int2 cell ) {\n"
	"\tuint mixed = uint ( cell.x ) * 374761393u + uint ( cell.y ) * 668265263u + uint ( post_knobs.h.w ) * 2246822519u;\n"
	"\tmixed = ( mixed ^ ( mixed >> 13u ) ) * 1274126177u;\n"
	"\tmixed = mixed ^ ( mixed >> 16u );\n"
	"\treturn ( float ( mixed & 65535u ) + float ( mixed >> 16u ) ) / 65535.0 - 1.0;\n"
	"}\n"
	"\n"
	"float3 graining_laid ( float3 color, float2 at ) {\n"
	"\tfloat2 place = at * post_knobs.h.z;\n"
	"\tfloat2 low = floor ( place );\n"
	"\tfloat2 part = place - low;\n"
	"\tfloat sum = 0.0;\n"
	"\tfloat squares = 0.0;\n"
	"\tfor ( int i = 0; i < 4; i++ ) {\n"
	"\t\tint2 off = int2 ( i & 1, i >> 1 );\n"
	"\t\tfloat share = ( off.x == 1 ? part.x : 1.0 - part.x ) * ( off.y == 1 ? part.y : 1.0 - part.y );\n"
	"\t\tsum += graining_speck ( int2 ( low ) + off ) * share;\n"
	"\t\tsquares += share * share;\n"
	"\t}\n"
	"\tfloat3 shown = clamp ( color, float3 ( 0.0 ), float3 ( 1.0 ) );\n"
	"\tfloat luma = dot ( shown, float3 ( 0.2126, 0.7152, 0.0722 ) );\n"
	"\treturn shown + sum * 2.4494897 / sqrt ( squares ) * post_knobs.h.y * 4.0 * luma * ( 1.0 - luma );\n"
	"}\n"
	"\n";

void graphics::graining_knobs ( const post_settings& settings, int32_t height, double time, float* out ) {

	out [ 0 ] = settings.grain * GRAINING_DEEPEST;
	out [ 1 ] = 1.0f / stock::max ( settings.grain_size * static_cast < float > ( height ) / 1080.0f, 1.0f );
	out [ 2 ] = static_cast < float > ( static_cast < int64_t > ( time * GRAINING_STEADY ) % GRAINING_TURNS );

}