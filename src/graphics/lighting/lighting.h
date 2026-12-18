#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define LIGHTING_FALLOFF_SIDE 128
#define LIGHTING_FALLOFF_KEY "lathe light falloff"

namespace graphics {

	struct flat_light {

		float center [ 2 ] = { 0.0f, 0.0f };
		float radius = 1.0f;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		int32_t first = 0;
		int32_t count = 0;
		bool convex = false;

	};

	struct light_layer {

		float ambient [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		int32_t target = -1;
		int32_t first = 0;
		int32_t count = 0;
		int32_t fan_first = 0;
		int32_t fan_count = 0;
		int32_t falloff = -1;
		int32_t width = 0;
		int32_t height = 0;

	};

	bool lighting_falloff ( int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba );

	float lighting_strength ( float distance, float radius );

}