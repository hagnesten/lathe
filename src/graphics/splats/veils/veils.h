#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/drawing/drawing.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/sampling/sampling.h"

#define VEILS_KINDS 2

namespace graphics {

	extern const char* const veils_source;

	struct veil_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader pixels [ VEILS_KINDS ];
		gpu::bind_layout layouts [ VEILS_KINDS ] [ 4 ];
		sampled_pipeline pipelines [ VEILS_KINDS ];
		int32_t bindings [ VEILS_KINDS ] = { };

	};

	struct veil_picture {

		gpu::texture light;
		gpu::bind_set set;
		int32_t width = 0;
		int32_t height = 0;
		int32_t samples = 0;

	};

	bool veils_begin ( veil_drawer& drawer, gpu::device on, gpu::format light, gpu::format depth, stock::text& problem );

	void veils_end ( veil_drawer& drawer );

	bool veils_make ( veil_drawer& drawer, int32_t width, int32_t height, int32_t samples, veil_picture& out );

	void veils_drop ( gpu::device on, veil_picture& which );

	bool veils_open ( veil_drawer& drawer, gpu::commands list, veil_picture& into, const gpu::pass_desc& over, int32_t samples );

	bool veils_close ( veil_drawer& drawer, gpu::commands list, const veil_picture& from, gpu::pass_desc& over, int32_t samples );

}