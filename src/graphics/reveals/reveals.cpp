#include "graphics/reveals/reveals.h"
#include "gpu/formats/formats.h"
#include "stock/math/scalar/scalar.h"

constinit const char* const graphics::reveals_source =
	"float3 reveal_step ( uint step ) {\n"
	"\tif ( step == 0u )\n"
	"\t\treturn float3 ( 0.6, 0.6, 0.6 );\n"
	"\tif ( step == 1u )\n"
	"\t\treturn float3 ( 0.25, 0.5, 0.95 );\n"
	"\tif ( step == 2u )\n"
	"\t\treturn float3 ( 0.2, 0.75, 0.75 );\n"
	"\tif ( step == 3u )\n"
	"\t\treturn float3 ( 0.35, 0.75, 0.3 );\n"
	"\tif ( step == 4u )\n"
	"\t\treturn float3 ( 0.95, 0.8, 0.25 );\n"
	"\tif ( step == 5u )\n"
	"\t\treturn float3 ( 0.95, 0.5, 0.2 );\n"
	"\tif ( step == 7u )\n"
	"\t\treturn float3 ( 0.7, 0.35, 0.9 );\n"
	"\treturn float3 ( 0.9, 0.25, 0.25 );\n"
	"}\n"
	"\n"
	"uint reveal_ring ( float3 world ) {\n"
	"\tfloat4 setup = mesh_lamps [ 16u ];\n"
	"\tif ( setup.y < 0.5 )\n"
	"\t\treturn 0u;\n"
	"\tfor ( uint c = 0u; c < uint ( setup.y ); c++ ) {\n"
	"\t\tfloat4x4 caster = mesh_ring ( c );\n"
	"\t\tfloat2 off = abs ( ( caster * float4 ( world, 1 ) ).xy - caster [ 3 ].xy ) * mesh_ring_knobs ( c ).z;\n"
	"\t\tif ( off.x < 1.0 && off.y < 1.0 )\n"
	"\t\t\treturn c % 6u + 1u;\n"
	"\t}\n"
	"\treturn 0u;\n"
	"}\n"
	"\n"
	"uint reveal_lamps ( uint count ) {\n"
	"\tuint step = 0u;\n"
	"\tfor ( uint left = count; left > 0u && step < 6u; left = left >> 1u )\n"
	"\t\tstep++;\n"
	"\treturn step;\n"
	"}\n"
	"\n"
	"float3 reveal_light ( float3 shown ) {\n"
	"\tfloat3 high = pow ( ( shown + float3 ( 0.055 ) ) / 1.055, float3 ( 2.4 ) );\n"
	"\treturn lerp ( high, shown / 12.92, step ( shown, float3 ( 0.04045 ) ) );\n"
	"}\n"
	"\n"
	"float3 reveal_baked ( float kind, float4 at, float3 seen, float3 world ) {\n"
	"\tfloat3 face = cross ( ddx ( world ), ddy ( world ) );\n"
	"\tfloat wide = length ( face );\n"
	"\tfloat lean = 0.4 + 0.6 * abs ( dot ( face, seen ) ) / max ( wide, 0.000000000001 );\n"
	"\tfloat2 texel = at.xy * float2 ( size ( mesh_baked ).xy );\n"
	"\tfloat2 across = ddx ( texel );\n"
	"\tfloat2 down = ddy ( texel );\n"
	"\tif ( at.z <= 0.0 )\n"
	"\t\treturn reveal_light ( ( kind > 18.5 ? reveal_step ( 0u ) : float3 ( 0.3, 0.12, 0.3 ) ) * lean );\n"
	"\tif ( kind < 18.5 )\n"
	"\t\treturn sample_level ( mesh_baked, mesh_sky_filter, float3 ( at.xy, floor ( at.w + 0.5 ) ), 0 ).rgb;\n"
	"\tfloat dense = sqrt ( abs ( across.x * down.y - across.y * down.x ) / max ( wide, 0.000000000001 ) );\n"
	"\tuint step = uint ( clamp ( log2 ( max ( dense * 1.02, 1.0 ) ) + 1.0, 1.0, 6.0 ) );\n"
	"\tint2 square = int2 ( floor ( texel ) );\n"
	"\treturn reveal_light ( reveal_step ( step ) * lean * ( ( ( square.x + square.y ) & 1 ) == 0 ? 1.0 : 0.7 ) );\n"
	"}\n"
	"\n"
	"float3 reveal ( float kind, surface made, float3 n, float3 seen, float3 world, float level, float4 baked ) {\n"
	"\tif ( kind > 30.5 )\n"
	"\t\treturn float3 ( dot ( made.through, float3 ( 0.2126, 0.7152, 0.0722 ) ) );\n"
	"\tif ( kind > 29.5 )\n"
	"\t\treturn float3 ( saturate ( made.rough ), saturate ( made.metal ), saturate ( made.shade ) );\n"
	"\tif ( kind > 17.5 )\n"
	"\t\treturn reveal_baked ( kind, baked, seen, world );\n"
	"\tif ( kind > 16.5 )\n"
	"\t\treturn float3 ( 0.125, 0.05, 0.02 );\n"
	"\tif ( kind > 15.5 )\n"
	"\t\treturn reveal_light ( float3 ( 0.75, 0.8, 0.85 ) );\n"
	"\tif ( kind < 6.5 )\n"
	"\t\treturn made.color.rgb;\n"
	"\tif ( kind < 7.5 )\n"
	"\t\treturn made.glow;\n"
	"\tif ( kind < 8.5 )\n"
	"\t\treturn reveal_light ( float3 ( clamp ( made.metal, 0.0, 1.0 ) ) );\n"
	"\tif ( kind < 9.5 )\n"
	"\t\treturn reveal_light ( float3 ( clamp ( made.rough, 0.0, 1.0 ) ) );\n"
	"\tif ( kind < 10.5 )\n"
	"\t\treturn reveal_light ( float3 ( clamp ( made.shade, 0.0, 1.0 ) ) );\n"
	"\tif ( kind < 11.5 )\n"
	"\t\treturn reveal_light ( n * 0.5 + float3 ( 0.5 ) );\n"
	"\tfloat3 flat = cross ( ddx ( world ), ddy ( world ) );\n"
	"\tflat = flat * ( ( dot ( flat, seen ) < 0.0 ? -1.0 : 1.0 ) / max ( length ( flat ), 0.000000000001 ) );\n"
	"\tif ( kind < 12.5 )\n"
	"\t\treturn reveal_light ( flat * 0.5 + float3 ( 0.5 ) );\n"
	"\tuint step = kind < 13.5 ? reveal_ring ( world ) : ( kind < 14.5 ? reveal_lamps ( mesh_lamp_cell ( world ).y ) : min ( uint ( level + 0.5 ), 7u ) );\n"
	"\treturn reveal_light ( reveal_step ( step ) * ( 0.4 + 0.6 * abs ( dot ( flat, seen ) ) ) );\n"
	"}\n"
	"\n";

graphics::sampling_way graphics::reveals_way ( int32_t output ) {

	if ( output == REVEAL_EDGES )
		return sampling_way::EDGES;

	return output == REVEAL_LAYERS ? sampling_way::LAYERS : sampling_way::PLAIN;

}

void graphics::reveals_step_color ( int32_t output, int32_t step, float* out ) {

	const float layer [ 3 ] = { 0.125f, 0.05f, 0.02f };

	stock::bytes_copy ( out, reveals_colors [ step ], sizeof ( reveals_colors [ step ] ) );

	for ( int32_t i = 0; output == REVEAL_LAYERS && i < 3; i++ )
		out [ i ] = step == 0 ? 0.0f : gpu::format_srgb_encode ( stock::min ( layer [ i ] * static_cast < float > ( 1 << ( step - 1 ) ), 1.0f ) );

}

constinit const float graphics::reveals_colors [ REVEAL_STEPS + 1 ] [ 4 ] = {
	{ 0.6f, 0.6f, 0.6f, 1.0f },
	{ 0.25f, 0.5f, 0.95f, 1.0f },
	{ 0.2f, 0.75f, 0.75f, 1.0f },
	{ 0.35f, 0.75f, 0.3f, 1.0f },
	{ 0.95f, 0.8f, 0.25f, 1.0f },
	{ 0.95f, 0.5f, 0.2f, 1.0f },
	{ 0.9f, 0.25f, 0.25f, 1.0f },
	{ 0.7f, 0.35f, 0.9f, 1.0f }
};