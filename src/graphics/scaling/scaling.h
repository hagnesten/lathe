#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/timing/timing.h"

#define SCALING_STEP 0.05f
#define SCALING_LEAST 0.25f
#define SCALING_OVER 0.95
#define SCALING_AIM 0.85
#define SCALING_CALM 30

namespace graphics {

	struct scaling_settings {

		float scale = 1.0f;
		float least = 0.5f;
		float rate = 0.0f;
		float sharp = 0.25f;

	};

	struct scaling_eye {

		uint64_t camera = 0;
		int64_t used = 0;
		int32_t steps = 0;
		int32_t calm = 0;
		uint64_t seen = 0;
		uint64_t changed = 0;
		double before = 0.0;

	};

	float scaling_of ( const scaling_settings& settings, int32_t steps );

	double scaling_spent ( const gpu::timing_frame& timed );

	bool scaling_step ( scaling_eye& eye, const scaling_settings& settings, uint64_t timed, double spent );

}