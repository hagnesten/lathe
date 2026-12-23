#pragma once

#include "graphics/sampling/sampling.h"
#include "gpu/device/device.h"
#include "gpu/frames/frames.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "stock/strings/text/text.h"

#define NIGHTS_KNOBS 32
#define NIGHTS_STAR_WIDE 0.00107f

namespace graphics {

	struct night_look {

		bool on = false;
		float stars = 0.0f;
		float moon_size = 0.0f;
		float moon_light [ 3 ] = { };
		float sun [ 3 ] = { 0.0f, 1.0f, 0.0f };
		float moon [ 3 ] = { 0.0f, -1.0f, 0.0f };
		float pole [ 3 ] = { 0.0f, 1.0f, 0.0f };
		float spring [ 3 ] = { 1.0f, 0.0f, 0.0f };

	};

	struct night_painter {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::bind_layout layouts [ 4 ];
		sampled_pipeline pipeline;

	};

	extern const char* const nights_source;

	bool nights_begin ( night_painter& painter, gpu::device on, gpu::format color, gpu::format depth, stock::text& problem );

	void nights_end ( night_painter& painter );

	bool nights_draw ( night_painter& painter, gpu::commands list, const night_look& look, const float* sky, float pixels_high, int32_t samples );

}