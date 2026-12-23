#pragma once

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
		REVEAL_LEVELS

	};

	extern const char* const reveals_source;

	extern const float reveals_colors [ REVEAL_STEPS ] [ 4 ];

}