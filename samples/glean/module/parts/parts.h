#pragma once

#include "lathe.h"

#define GLEAN_RATE 60
#define GLEAN_TEXT 32.0f
#define GLEAN_MARGIN 24.0f
#define GLEAN_HEIGHT 720.0f
#define GLEAN_SCALE_LEAST 0.05f
#define GLEAN_BUTTON_START 0x02u

namespace glean {

	struct [[lathe::component]] player {

		float speed = 6.0f;

	};

	struct [[lathe::component]] coin {

		int32_t worth = 1;

	};

	struct [[lathe::component]] wall {

		float give = 0.0f;

	};

	struct [[lathe::resource]] tally {

		int32_t tick = 0;
		int32_t taken = 0;
		int32_t left = 0;
		int32_t done_tick = -1;
		bool done = false;

	};

}