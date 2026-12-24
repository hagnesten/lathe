#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/device/device.h"
#include "gpu/drawing/drawing.h"
#include "graphics/behind/behind.h"

#define MIRRORS_HEAD_ROWS 5

namespace graphics {

	extern const char* const mirrors_source;

	struct mirror_settings {

		float strength = 0.0f;
		float reach = 20.0f;
		float thick = 0.3f;
		float rough = 0.5f;
		float rays = 0.0f;
		float rays_reach = 300.0f;
		float rays_rough = 0.4f;

	};

	struct mirror_picture {

		behind_picture light;
		uint64_t camera = 0;
		double origin [ 3 ] = { };
		float view_projection [ 16 ] = { };
		bool known = false;

	};

	struct mirror_view {

		mirror_settings settings;
		const mirror_picture* before = nullptr;

	};

	void mirrors_back ( const mirror_picture& before, const double* origin, float* out );

	void mirrors_head ( const mirror_view& view, const double* origin, float* out );

	bool mirrors_keep ( behind_drawer& drawer, gpu::commands list, gpu::texture light, int32_t width, int32_t height, const float* view_projection, const double* origin, uint64_t camera, mirror_picture& out );

	void mirrors_drop ( behind_drawer& drawer, mirror_picture& which );

}