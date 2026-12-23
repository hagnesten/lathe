#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/instances/instances.h"
#include "graphics/stencils/stencils.h"

#define FAN_DRAW_DATA 80
#define FAN_VERTEX_BYTES 20

namespace graphics {

	extern const char* const fan_shader_source;

	struct fan_vertex {

		float position [ 2 ] = { 0.0f, 0.0f };
		float uv [ 2 ] = { 0.0f, 0.0f };
		uint8_t tint [ 4 ] = { 255, 255, 255, 255 };

	};

	struct fan_page_set {

		gpu::texture page;
		gpu::bind_set set;

	};

	struct fan_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		stencil_gate gate;
		gpu::sampler filter;
		int32_t page_binding = 0;
		int32_t filter_binding = 0;
		stock::list < fan_page_set > pages;
		instance_memory memory;
		int64_t offset = 0;
		stock::list < fan_vertex > vertices;
		stock::text problem;

	};

	bool fans_begin ( fan_drawer& drawer, gpu::device on, gpu::format target, const gpu::blend_desc& blend, bool smooth );

	void fans_end ( fan_drawer& drawer );

	void fans_clear ( fan_drawer& drawer );

	void fans_triangle ( fan_drawer& drawer, const float* a, const float* b, const float* c, const float* uv_a, const float* uv_b, const float* uv_c, const float* tint );

	gpu::bind_set fans_page_set ( fan_drawer& drawer, gpu::texture page );

	void fans_forget ( fan_drawer& drawer, gpu::texture page );

	bool fans_prepare ( fan_drawer& drawer );

	bool fans_draw_span ( fan_drawer& drawer, gpu::commands list, const float* camera, gpu::texture page, int32_t first, int32_t count, const stencil_cut* cut = nullptr );

}