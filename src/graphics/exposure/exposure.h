#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/resources/resources.h"
#include "graphics/post/post.h"

#define EXPOSURE_METER_SIDE 64
#define EXPOSURE_AROUND_HIGH 128

namespace graphics {

	extern const char* const exposure_shader_source;

	struct exposure_eye {

		uint64_t camera = 0;
		double time = 0.0;
		int64_t used = 0;
		gpu::texture meter;
		gpu::texture values [ 2 ];
		int32_t now = 0;
		bool settled = false;

	};

	struct exposure_around {

		gpu::texture pictures [ 2 ];
		int32_t width = 0;
		int32_t height = 0;

	};

	gpu::texture exposure_picture ( post_drawer& drawer, int32_t width, int32_t height, const char* name );

	bool exposure_eye_make ( post_drawer& drawer, exposure_eye& eye );

	void exposure_eye_drop ( post_drawer& drawer, exposure_eye& eye );

	void exposure_settle_knobs ( const exposure_settings& settings, float elapsed, bool jump, float* out );

	bool exposure_measure ( post_drawer& drawer, gpu::commands list, gpu::texture light, exposure_eye& eye, double time, const exposure_settings& settings );

	bool exposure_spread ( post_drawer& drawer, gpu::commands list, gpu::texture light, int32_t width, int32_t height, exposure_around& around );

	void exposure_around_drop ( post_drawer& drawer, exposure_around& around );

}