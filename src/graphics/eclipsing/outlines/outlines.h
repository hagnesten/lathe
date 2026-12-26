#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/drawing/drawing.h"
#include "graphics/eclipsing/eclipses/eclipses.h"
#include "graphics/eclipsing/sifting/sifting.h"
#include "graphics/sampling/sampling.h"

#define OUTLINES_SLOTS 5
#define OUTLINES_KNOBS 32
#define OUTLINES_POINTS 24

namespace graphics {

	struct mesh_drawer;

	struct outline_state {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::bind_layout layouts [ 4 ];
		sampled_pipeline lines;
		int32_t slots [ OUTLINES_SLOTS ] = { };
		stock::text problem;
		bool begun = false;

	};

	bool outlines_begin ( outline_state& state, const mesh_drawer& drawer );

	void outlines_end ( outline_state& state );

	bool outlines_one ( outline_state& state, gpu::commands list, const sift_view& from, gpu::buffer knobs, int32_t samples );

	bool outlines_draw ( outline_state& state, const mesh_drawer& drawer, gpu::commands list, const eclipse_view& from, int32_t samples );

	extern const char* const outlines_source;

}