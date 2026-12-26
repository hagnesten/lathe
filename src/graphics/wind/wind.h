#pragma once

#include "stock/essentials/integers/integers.h"

#define WIND_NEAR_MOST 4
#define WIND_VALUE_BYTES 160
#define WIND_NEAR_CALM 0.1f

#define WIND_NEAR_FIELDS \
	"\tfloat4 wind_from0;\n" \
	"\tfloat4 wind_push0;\n" \
	"\tfloat4 wind_from1;\n" \
	"\tfloat4 wind_push1;\n" \
	"\tfloat4 wind_from2;\n" \
	"\tfloat4 wind_push2;\n" \
	"\tfloat4 wind_from3;\n" \
	"\tfloat4 wind_push3;\n"

#define WIND_NEAR_CODE \
	"float2 wind_near ( float3 foot, float4 from, float4 push ) {\n" \
	"\tfloat3 away = foot - from.xyz;\n" \
	"\tfloat share = saturate ( 1.0 - dot ( away, away ) * from.w * from.w );\n" \
	"\treturn ( push.xy + away.xz * ( push.z / max ( length ( away.xz ), 0.1 / max ( from.w, 0.00001 ) ) ) ) * ( share * share );\n" \
	"}\n" \
	"\n" \
	"float2 wind_added ( float3 foot ) {\n" \
	"\tif ( mesh_material.wind_from0.w <= 0 )\n" \
	"\t\treturn float2 ( 0.0 );\n" \
	"\tfloat2 all = wind_near ( foot, mesh_material.wind_from0, mesh_material.wind_push0 );\n" \
	"\tall += wind_near ( foot, mesh_material.wind_from1, mesh_material.wind_push1 );\n" \
	"\tall += wind_near ( foot, mesh_material.wind_from2, mesh_material.wind_push2 );\n" \
	"\treturn all + wind_near ( foot, mesh_material.wind_from3, mesh_material.wind_push3 );\n" \
	"}\n" \
	"\n"

namespace graphics {

	struct mesh_drawer;

	struct mesh_item;

	struct mesh_instance;

	struct material_slot;

	struct solid_batch;

	extern const char* const wind_values_source;

	extern const char* const wind_source;

	struct wind_blower {

		double place [ 3 ] = { };
		float reach = 0.0f;
		float toward [ 2 ] = { };
		float outward = 0.0f;
		float strength = 0.0f;
		float speed = 0.0f;

	};

	struct wind_state {

		float toward [ 2 ] = { };
		float strength = 0.0f;
		float gusts = 0.0f;
		float speed = 0.0f;
		double turns = 0.0;
		wind_blower near [ WIND_NEAR_MOST ];
		int32_t near_count = 0;

	};

	struct wind_values {

		float bend [ 4 ] = { };
		float phase [ 4 ] = { };
		float near [ WIND_NEAR_MOST ] [ 8 ] = { };

	};

	static_assert ( sizeof ( wind_values ) == WIND_VALUE_BYTES, "the wind is read as ten float4 by the shaders" );

	float wind_most ( const wind_state& wind );

	void wind_near_add ( wind_state& wind, const wind_blower& one, const double* eye );

	void wind_blow ( const wind_blower& one, const double* at, float times, float* into );

	void wind_near_at ( const wind_state& wind, const double* foot, float* out );

	void wind_air ( const wind_state& wind, const double* at, float* out );

	void wind_values_of ( const wind_state& wind, float sway, float flutter, wind_values& out, double height = 0.0 );

	float wind_reach ( const wind_state& wind, const material_slot& of );

	float wind_reach_most ( const mesh_drawer& drawer, const solid_batch& of );

	uint64_t wind_key ( const wind_state& wind, double height = 0.0 );

	uint64_t wind_shadow_key ( const mesh_drawer& drawer, const solid_batch* standing, const mesh_item* items, int32_t count, float texel );

	bool wind_place ( const mesh_drawer& drawer, const mesh_item& item, float low, float high, mesh_instance& into );

}