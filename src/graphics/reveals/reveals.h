#pragma once

#include "graphics/sampling/sampling.h"
#include "stock/essentials/integers/integers.h"

#define REVEAL_STEPS 7

namespace graphics {

	enum reveal : int32_t {

		REVEAL_GRAY = 5,
		REVEAL_COLOR,
		REVEAL_GLOW,
		REVEAL_METAL,
		REVEAL_ROUGH,
		REVEAL_SHADE,
		REVEAL_NORMALS,
		REVEAL_FACETS,
		REVEAL_RINGS,
		REVEAL_LAMPS,
		REVEAL_LEVELS,
		REVEAL_EDGES,
		REVEAL_LAYERS,
		REVEAL_BAKED,
		REVEAL_TEXELS,
		REVEAL_HIDDEN,
		REVEAL_WORN = 30,
		REVEAL_THROUGH

	};

	sampling_way reveals_way ( int32_t output );

	void reveals_step_color ( int32_t output, int32_t step, float* out );

	extern const char* const reveals_source;

	extern const float reveals_colors [ REVEAL_STEPS + 1 ] [ 4 ];

}