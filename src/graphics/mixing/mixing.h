#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/drawing/drawing.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/sampling/sampling.h"

namespace graphics {

	extern const char* const mixing_source;

	extern const char* const mixing_shader_source;

	struct mixing_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader pixels [ 2 ];
		gpu::bind_layout layouts [ 2 ] [ 4 ];
		sampled_pipeline pipelines [ 2 ];
		int32_t clear_binding [ 2 ] = { };
		int32_t light_binding [ 2 ] = { };
		stock::text problem;

	};

	struct mixing_picture {

		gpu::texture clear;
		gpu::texture light;
		gpu::bind_set set;
		int32_t width = 0;
		int32_t height = 0;
		int32_t samples = 0;

	};

	struct mixing_scene {

		mixing_drawer* by = nullptr;
		mixing_picture* into = nullptr;

	};

	void mixing_desc ( gpu::pipeline_desc& desc );

	bool mixing_begin ( mixing_drawer& drawer, gpu::device on, gpu::format light, gpu::format depth );

	bool mixing_ready ( mixing_drawer& drawer, int32_t samples );

	void mixing_end ( mixing_drawer& drawer );

	bool mixing_make ( mixing_drawer& drawer, const gpu::pass_desc& scene, int32_t samples, mixing_picture& out );

	void mixing_drop ( mixing_drawer& drawer, mixing_picture& which );

	bool mixing_open ( gpu::commands list, mixing_scene& scene, const gpu::pass_desc& over, int32_t samples );

	bool mixing_close ( gpu::commands list, mixing_scene& scene, gpu::pass_desc& over, int32_t samples );

}