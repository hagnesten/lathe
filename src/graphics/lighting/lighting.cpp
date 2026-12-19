#include "graphics/lighting/lighting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

constinit const char* const graphics::lighting_sprite_source =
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
	"}\n"
	"\n"
	"[material] texture2d sprite_page;\n"
	"[material] sampler sprite_filter;\n"
	"\n"
	"struct lit_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 uv;\n"
	"\tfloat2 corner;\n"
	"\tfloat2 screen;\n"
	"\tfloat4 tint;\n"
	"}\n"
	"\n"
	"vertex lit_to_pixel lit_vertex ( sprite_instance from, uint corner_index : vertex_index ) {\n"
	"\tlit_to_pixel out;\n"
	"\tfloat2 corner = float2 ( float ( corner_index & 1u ), float ( ( corner_index >> 1u ) & 1u ) );\n"
	"\tfloat2 local = ( corner - 0.5 ) * from.size;\n"
	"\tfloat c = cos ( from.angle );\n"
	"\tfloat s = sin ( from.angle );\n"
	"\tfloat2 turned = float2 ( local.x * c - local.y * s, local.x * s + local.y * c );\n"
	"\tout.position = sprite_camera.view * float4 ( from.center + turned, 0, 1 );\n"
	"\tout.uv = lerp ( from.uv_low, from.uv_high, corner );\n"
	"\tout.corner = corner;\n"
	"\tout.screen = float2 ( out.position.x * 0.5 + 0.5, 0.5 - out.position.y * 0.5 );\n"
	"\tout.tint = from.tint;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 normal_pixel ( lit_to_pixel from ) {\n"
	"\tfloat4 seen = sample ( sprite_page, sprite_filter, from.uv );\n"
	"\tif ( seen.a < 0.5 )\n"
	"\t\tdiscard;\n"
	"\tuint flags = uint ( from.tint.b * 255.0 + 0.5 );\n"
	"\tif ( ( flags & 1u ) == 0u )\n"
	"\t\treturn float4 ( 0.5, 0.5, 1.0, 0.0 );\n"
	"\tfloat across = ( flags & 2u ) != 0u ? -1.0 : 1.0;\n"
	"\tfloat upward = ( flags & 4u ) != 0u ? -1.0 : 1.0;\n"
	"\tfloat3 n = seen.rgb * 2.0 - 1.0;\n"
	"\tfloat c = from.tint.r * 2.0 - 1.0;\n"
	"\tfloat s = from.tint.g * 2.0 - 1.0;\n"
	"\tfloat2 down = float2 ( n.x * across, -n.y * upward );\n"
	"\tfloat2 turned = float2 ( down.x * c - down.y * s, down.x * s + down.y * c );\n"
	"\tfloat3 placed = normalize ( float3 ( turned.x, -turned.y, max ( n.z, 0.0 ) + 0.0001 ) );\n"
	"\treturn float4 ( placed * 0.5 + 0.5, 1.0 );\n"
	"}\n"
	"\n"
	"pixel float4 lit_pixel ( lit_to_pixel from ) {\n"
	"\tfloat2 off = ( from.corner - 0.5 ) * 2.0;\n"
	"\tfloat d = length ( off );\n"
	"\tif ( d >= 1.0 )\n"
	"\t\tdiscard;\n"
	"\tfloat share = 1.0 - d;\n"
	"\tfloat strength = share * share * ( 3.0 - 2.0 * share );\n"
	"\tfloat4 n = sample ( sprite_page, sprite_filter, from.screen );\n"
	"\tfloat facing = 1.0;\n"
	"\tif ( n.a > 0.5 ) {\n"
	"\t\tfloat3 normal = normalize ( n.rgb * 2.0 - 1.0 + float3 ( 0.0, 0.0, 0.0001 ) );\n"
	"\t\tfloat3 toward = normalize ( float3 ( -off.x, off.y, from.tint.a * 2.0 + 0.0001 ) );\n"
	"\t\tfacing = max ( dot ( normal, toward ), 0.0 );\n"
	"\t}\n"
	"\treturn float4 ( from.tint.rgb * ( strength * facing ), strength );\n"
	"}";

constinit const char* const graphics::lighting_fan_source =
	"struct fan_point {\n"
	"\tfloat2 at;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 tint;\n"
	"}\n"
	"\n"
	"[draw] uniform fan_camera {\n"
	"\tfloat4x4 view;\n"
	"}\n"
	"\n"
	"[material] texture2d fan_page;\n"
	"[material] sampler fan_filter;\n"
	"\n"
	"struct lit_fan_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 uv;\n"
	"\tfloat2 screen;\n"
	"\tfloat4 tint;\n"
	"}\n"
	"\n"
	"vertex lit_fan_to_pixel lit_fan_vertex ( fan_point from ) {\n"
	"\tlit_fan_to_pixel out;\n"
	"\tout.position = fan_camera.view * float4 ( from.at, 0, 1 );\n"
	"\tout.uv = from.uv;\n"
	"\tout.screen = float2 ( out.position.x * 0.5 + 0.5, 0.5 - out.position.y * 0.5 );\n"
	"\tout.tint = from.tint;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 lit_fan_pixel ( lit_fan_to_pixel from ) {\n"
	"\tfloat2 off = ( from.uv - 0.5 ) * 2.0;\n"
	"\tfloat d = length ( off );\n"
	"\tif ( d >= 1.0 )\n"
	"\t\tdiscard;\n"
	"\tfloat share = 1.0 - d;\n"
	"\tfloat strength = share * share * ( 3.0 - 2.0 * share );\n"
	"\tfloat4 n = sample ( fan_page, fan_filter, from.screen );\n"
	"\tfloat facing = 1.0;\n"
	"\tif ( n.a > 0.5 ) {\n"
	"\t\tfloat3 normal = normalize ( n.rgb * 2.0 - 1.0 + float3 ( 0.0, 0.0, 0.0001 ) );\n"
	"\t\tfloat3 toward = normalize ( float3 ( -off.x, off.y, from.tint.a * 2.0 + 0.0001 ) );\n"
	"\t\tfacing = max ( dot ( normal, toward ), 0.0 );\n"
	"\t}\n"
	"\treturn float4 ( from.tint.rgb * ( strength * facing ), strength );\n"
	"}";

bool graphics::lighting_falloff ( int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba ) {

	width = LIGHTING_FALLOFF_SIDE;
	height = LIGHTING_FALLOFF_SIDE;
	rgba.fill ( width * height * 4, 0 );

	float half = static_cast < float > ( LIGHTING_FALLOFF_SIDE ) * 0.5f;

	for ( int32_t y = 0; y < height; y++ ) {

		for ( int32_t x = 0; x < width; x++ ) {

			float dx = ( static_cast < float > ( x ) + 0.5f - half ) / half;
			float dy = ( static_cast < float > ( y ) + 0.5f - half ) / half;
			float strength = lighting_strength ( stock::sqrt ( dx * dx + dy * dy ), 1.0f );
			uint8_t value = static_cast < uint8_t > ( stock::clamp ( strength * 255.0f + 0.5f, 0.0f, 255.0f ) );
			uint8_t* at = rgba.data ( ) + ( y * width + x ) * 4;

			at [ 0 ] = value;
			at [ 1 ] = value;
			at [ 2 ] = value;
			at [ 3 ] = value;

		}

	}

	return side >= 0;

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

float graphics::lighting_height_share ( float height, float radius ) {

	if ( !( radius > 0.0f ) || !( height > 0.0f ) )
		return 0.0f;

	return stock::clamp ( height / radius * LIGHTING_HEIGHT_SCALE, 0.0f, 1.0f );

}