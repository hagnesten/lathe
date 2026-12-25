#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/drawing/drawing.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/creases/creases.h"
#include "graphics/traced/meeting/meeting.h"

#define RELIGHTING_PICTURES 5
#define RELIGHTING_SMOOTHS 4
#define RELIGHTING_STEP 2

namespace graphics {

	extern const char* const relighting_source;

	struct relighting_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader blend;
		gpu::shader smooth;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline blend_pipeline;
		gpu::pipeline smooth_pipeline;
		int32_t bindings [ RELIGHTING_PICTURES ] = { };
		stock::text problem;

	};

	struct relighting_picture {

		gpu::texture fresh;
		gpu::texture fresh_by;
		gpu::texture light [ 2 ];
		gpu::texture by [ 2 ];
		gpu::texture smooth;
		int32_t width = 0;
		int32_t height = 0;
		int32_t now = 0;
		bool known = false;
		uint64_t camera = 0;
		mirror_picture before;

	};

	bool relighting_begin ( relighting_drawer& drawer, gpu::device on );

	void relighting_end ( relighting_drawer& drawer );

	int32_t relighting_size ( int32_t met );

	bool relighting_make ( relighting_drawer& drawer, int32_t width, int32_t height, relighting_picture& out );

	void relighting_drop ( relighting_drawer& drawer, relighting_picture& which );

	bool relighting_draw ( relighting_drawer& drawer, gpu::commands list, const meeting_view& view, const meeting_picture& from, relighting_picture& into );

	bool relighting_pass ( relighting_drawer& drawer, gpu::commands list, gpu::pipeline with, const crease_knobs& knobs, const gpu::texture* pictures, const gpu::texture* into, int32_t count, const char* name );

}