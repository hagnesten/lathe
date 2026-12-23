#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/device/device.h"
#include "gpu/pipelines/pipelines.h"

#define FOGS_DRAW_DATA 112
#define FOGS_HEAD_ROWS 3

namespace graphics {

	struct mesh_drawer;

	struct mesh_light;

	extern const char* const fogs_source;

	extern const char* const fogs_share_source;

	extern const char* const fogs_sky_source;

	struct fog_state {

		float density = 0.0f;
		float thinning = 0.0f;
		double height = 0.0;
		float start = 0.0f;
		float most = 1.0f;
		float color [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float sun = 0.0f;
		float focus = 8.0f;
		float haze = 0.0f;
		float haze_spread = 0.5f;

	};

	bool fogs_soften ( const mesh_light& light, const float* view_projection );

	bool fogs_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth );

	void fogs_end ( mesh_drawer& drawer );

	void fogs_head ( const mesh_light& light, float* out );

	bool fogs_draw_sky ( mesh_drawer& drawer, gpu::commands list, const mesh_light& light, const float* view_projection, const float* eye );

}