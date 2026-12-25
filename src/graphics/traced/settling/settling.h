#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/drawing/drawing.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/creases/creases.h"
#include "graphics/traced/meeting/meeting.h"

#define SETTLING_PICTURES 7
#define SETTLING_SMOOTHS 3
#define SETTLING_MATTE_SMOOTHS 5

namespace graphics {

	extern const char* const settling_source;

	struct settling_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader blend;
		gpu::shader smooth;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline blend_pipeline;
		gpu::pipeline smooth_pipeline;
		gpu::sampler filter;
		int32_t bindings [ SETTLING_PICTURES + 1 ] = { };
		stock::text problem;

	};

	struct settling_picture {

		gpu::texture light [ 2 ];
		gpu::texture quick [ 2 ];
		gpu::texture kept [ 2 ];
		gpu::texture smooth [ 2 ];
		int32_t now = 0;
		bool known = false;
		uint64_t camera = 0;
		uint64_t turn = 0;
		mirror_picture before;

	};

	bool settling_begin ( settling_drawer& drawer, gpu::device on );

	void settling_end ( settling_drawer& drawer );

	bool settling_make ( settling_drawer& drawer, int32_t width, int32_t height, settling_picture& out );

	void settling_drop ( settling_drawer& drawer, settling_picture& which );

	bool settling_draw ( settling_drawer& drawer, gpu::commands list, const meeting_view& view, const meeting_picture& from, uint64_t camera, settling_picture& into );

	void settling_knobs ( const meeting_view& view, const settling_picture& of, const meeting_picture& from, crease_knobs& out );

	bool settling_pass ( settling_drawer& drawer, gpu::commands list, gpu::pipeline with, const crease_knobs& knobs, const gpu::texture* pictures, const gpu::texture* into, int32_t count, const char* name );

}