#pragma once

#include "stock/essentials/integers/integers.h"

namespace graphics {

	enum class meeting_kind : int32_t {

		NONE,
		MIRROR,
		MATTE,
		MATTE_AGAIN

	};

	struct spill_settings {

		float strength = 0.0f;
		float rays = 0.0f;
		float reach = 300.0f;

	};

	extern const char* const meeting_plain_source;

	extern const char* const meeting_source;

}