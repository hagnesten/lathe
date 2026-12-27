#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/drawing/drawing.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/resolving/resolving.h"

#define BEHIND_MIPS_MOST 8
#define BEHIND_TAKES_MOST 4

namespace graphics {

	extern const char* const behind_shader_source;

	struct behind_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		gpu::sampler filter;
		int32_t binding = 0;
		int32_t filter_binding = 0;
		stock::text problem;

	};

	struct behind_picture {

		gpu::texture picture;
		gpu::view levels [ BEHIND_MIPS_MOST ];
		gpu::bind_set sources [ BEHIND_MIPS_MOST ];
		int32_t mips = 0;
		int32_t width = 0;
		int32_t height = 0;

	};

	typedef bool ( *solid_break_work ) ( gpu::commands list, void* data );

	struct solid_break {

		solid_break_work work = nullptr;
		void* data = nullptr;

	};

	struct behind_scene {

		behind_drawer* by = nullptr;
		behind_picture* into = nullptr;
		resolving_drawer* resolving = nullptr;
		gpu::bind_set samples_set;
		gpu::texture light;
		int32_t samples = 1;
		float gain = 0.0f;
		gpu::pass_desc pass;

	};

	bool behind_begin ( behind_drawer& drawer, gpu::device on, gpu::format light );

	void behind_end ( behind_drawer& drawer );

	bool behind_make ( behind_drawer& drawer, gpu::texture light, int32_t width, int32_t height, behind_picture& out );

	void behind_drop ( behind_drawer& drawer, behind_picture& which );

	bool behind_fill ( gpu::commands list, behind_drawer& drawer, behind_picture& into );

	bool behind_stop ( gpu::commands list, behind_scene& scene );

	bool behind_go ( gpu::commands list, behind_scene& scene );

	bool behind_take ( gpu::commands list, behind_scene& scene );

}