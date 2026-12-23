#pragma once

#include "stock/essentials/integers/integers.h"

#define WIND_VALUE_BYTES 32

namespace graphics {

	struct mesh_drawer;

	struct mesh_item;

	struct mesh_instance;

	struct material_slot;

	struct solid_batch;

	extern const char* const wind_values_source;

	extern const char* const wind_source;

	struct wind_state {

		float toward [ 2 ] = { };
		float strength = 0.0f;
		float gusts = 0.0f;
		double turns = 0.0;

	};

	struct wind_values {

		float bend [ 4 ] = { };
		float phase [ 4 ] = { };

	};

	static_assert ( sizeof ( wind_values ) == WIND_VALUE_BYTES, "the wind is read as two float4 by the shaders" );

	void wind_values_of ( const wind_state& wind, float sway, float flutter, wind_values& out );

	float wind_reach ( const wind_state& wind, const material_slot& of );

	float wind_reach_most ( const mesh_drawer& drawer, const solid_batch& of );

	uint64_t wind_key ( const wind_state& wind );

	uint64_t wind_shadow_key ( const mesh_drawer& drawer, const solid_batch* standing, const mesh_item* items, int32_t count, float texel );

	bool wind_place ( const mesh_drawer& drawer, const mesh_item& item, float low, float high, mesh_instance& into );

}