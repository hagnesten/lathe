#include "graphics/lighting/lighting.h"
#include "graphics/stencils/stencils.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

constinit const char* const graphics::lighting_normal_source =
	STENCIL_PLAIN
	"struct sprite_instance {\n"
	"\tfloat2 center;\n"
	"\tfloat2 size;\n"
	"\tfloat angle;\n"
	"\tfloat2 uv_low;\n"
	"\tfloat2 uv_high;\n"
	"\tfloat4 tint;\n"
	"}\n"
	"\n"
	"[draw] uniform sprite_camera {\n"
	"\tfloat4x4 view;\n"
	"\tfloat4 cut;\n"
	"}\n"
	"\n"
	"[material] texture2d sprite_page;\n"
	"[material] sampler sprite_filter;\n"
	"\n"
	"struct normal_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 tint;\n"
	"}\n"
	"\n"
	"vertex normal_to_pixel normal_vertex ( sprite_instance from, uint corner_index : vertex_index ) {\n"
	"\tnormal_to_pixel out;\n"
	"\tfloat2 corner = float2 ( float ( corner_index & 1u ), float ( ( corner_index >> 1u ) & 1u ) );\n"
	"\tfloat2 local = ( corner - 0.5 ) * from.size;\n"
	"\tfloat c = cos ( from.angle );\n"
	"\tfloat s = sin ( from.angle );\n"
	"\tfloat2 turned = float2 ( local.x * c - local.y * s, local.x * s + local.y * c );\n"
	"\tout.position = sprite_camera.view * float4 ( from.center + turned, 0, 1 );\n"
	"\tout.uv = lerp ( from.uv_low, from.uv_high, corner );\n"
	"\tout.tint = from.tint;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 normal_pixel ( normal_to_pixel from ) {\n"
	"\tfloat4 seen = sample ( sprite_page, sprite_filter, from.uv );\n"
	"\tif ( seen.a * stencil_share ( from.position.xy, sprite_camera.cut ) < 0.5 )\n"
	"\t\tdiscard;\n"
	"\tuint flags = uint ( from.tint.b * 255.0 + 0.5 );\n"
	"\tif ( ( flags & 1u ) == 0u )\n"
	"\t\treturn float4 ( 0.5, 0.5, 0.0, 0.0 );\n"
	"\tfloat across = ( flags & 2u ) != 0u ? -1.0 : 1.0;\n"
	"\tfloat upward = ( flags & 4u ) != 0u ? -1.0 : 1.0;\n"
	"\tfloat3 n = seen.rgb * 2.0 - 1.0;\n"
	"\tfloat c = from.tint.r * 2.0 - 1.0;\n"
	"\tfloat s = from.tint.g * 2.0 - 1.0;\n"
	"\tfloat2 down = float2 ( n.x * across, -n.y * upward );\n"
	"\tfloat2 turned = float2 ( down.x * c - down.y * s, down.x * s + down.y * c );\n"
	"\tfloat3 placed = normalize ( float3 ( turned.x, -turned.y, max ( n.z, 0.0 ) + 0.0001 ) );\n"
	"\treturn float4 ( placed.xy * 0.5 + 0.5, 0.0, 1.0 );\n"
	"}";

bool graphics::lighting_flat ( int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba ) {

	const uint8_t flat [ 4 ] = { 128, 128, 0, 0 };

	width = side;
	height = side;

	for ( int32_t i = 0; i < side * side; i++ )
		rgba.add ( flat, 4 );

	return true;

}

bool graphics::lighting_white ( int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba ) {

	width = side;
	height = side;
	rgba.fill ( side * side * 4, 255 );

	return true;

}

float graphics::lighting_strength ( float distance, float radius ) {

	if ( !( radius > 0.0f ) || distance >= radius )
		return 0.0f;

	float share = 1.0f - distance / radius;

	return share * share * ( 3.0f - 2.0f * share );

}

void graphics::lighting_normal_tint ( float angle, bool normals, bool flip_x, bool flip_y, float* tint ) {

	uint32_t flags = ( normals ? LIGHTING_NORMALS : 0u ) | ( flip_x ? LIGHTING_FLIP_X : 0u ) | ( flip_y ? LIGHTING_FLIP_Y : 0u );

	tint [ 0 ] = stock::cos ( angle ) * 0.5f + 0.5f;
	tint [ 1 ] = stock::sin ( angle ) * 0.5f + 0.5f;
	tint [ 2 ] = static_cast < float > ( flags ) / 255.0f;
	tint [ 3 ] = 1.0f;

}