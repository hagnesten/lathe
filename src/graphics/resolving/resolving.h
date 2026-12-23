#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"

#define RESOLVING_KNOB_BYTES 16

namespace graphics {

	extern const char* const resolving_shader_source;

	struct resolving_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::shader first_pixel;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		gpu::pipeline first;
		int32_t binding = 0;
		stock::text problem;

	};

	bool resolving_begin ( resolving_drawer& drawer, gpu::device on, gpu::format light );

	void resolving_end ( resolving_drawer& drawer );

	gpu::bind_set resolving_set ( resolving_drawer& drawer, gpu::texture samples );

	bool resolving_draw ( resolving_drawer& drawer, gpu::commands list, gpu::bind_set from, gpu::texture into, int32_t width, int32_t height, int32_t samples, float gain );

	bool resolving_first ( resolving_drawer& drawer, gpu::commands list, gpu::bind_set from, gpu::texture into, int32_t width, int32_t height, int32_t samples );

	bool resolving_run ( resolving_drawer& drawer, gpu::commands list, gpu::pipeline by, gpu::bind_set from, gpu::texture into, int32_t width, int32_t height, int32_t samples, float gain );

}