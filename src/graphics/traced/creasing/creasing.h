#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/drawing/drawing.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/traced/around/around.h"
#include "graphics/traced/meeting/meeting.h"

#define CREASING_ITEMS 4

namespace graphics {

	extern const char* const creasing_source;

	struct creasing_drawer {

		gpu::device on;
		gpu::shader trace;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		int32_t bindings [ CREASING_ITEMS ] = { };
		stock::text problem;

	};

	bool creasing_begin ( creasing_drawer& drawer, gpu::device on, bool own );

	void creasing_end ( creasing_drawer& drawer );

	bool creasing_make ( creasing_drawer& drawer, int32_t width, int32_t height, meeting_picture& out );

	bool creasing_draw ( creasing_drawer& drawer, const around_state& around, gpu::commands list, const meeting_view& view, const crease_settings& settings, const meeting_picture& into );

}