#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/frames/frames.h"
#include "gpu/resources/resources.h"

#define PROBING_SIDE 5

namespace graphics {

	enum class probe_state : int32_t {

		NONE,
		ASKED,
		COPIED,
		FOUND,
		MISSED

	};

	struct light_probe {

		gpu::buffer back;
		probe_state state = probe_state::NONE;
		uint64_t frame = 0;
		float x = 0.0f;
		float y = 0.0f;
		int32_t width = 0;
		int32_t height = 0;

	};

	void probing_ask ( light_probe& probe, float x, float y );

	bool probing_copy ( gpu::device on, gpu::commands list, gpu::texture light, int32_t width, int32_t height, float across, float down, light_probe& probe );

	probe_state probing_take ( gpu::device on, light_probe& probe, float* light );

}