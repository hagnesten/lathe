#pragma once

#include "lathe.h"

#define LEDGE_RATE 60
#define LEDGE_TEXT 32.0f
#define LEDGE_MARGIN 24.0f
#define LEDGE_HEIGHT 720.0f
#define LEDGE_SCALE_LEAST 0.05f
#define LEDGE_SHADOW 3.0f
#define LEDGE_BUTTON_JUMP 0x01u
#define LEDGE_COYOTE 6
#define LEDGE_BUFFER 6
#define LEDGE_AIR_MOST 1000
#define LEDGE_FOOT 0.1f
#define LEDGE_FALL -20.0
#define LEDGE_CUT 0.4f
#define LEDGE_REACH 0.6

namespace ledge {

	struct [[lathe::component]] hero {

		float speed = 7.0f;
		float accel = 70.0f;
		float jump = 12.0f;
		float half_width = 0.4f;
		float half_height = 0.5f;
		float start_x = 0.0f;
		float start_y = 0.0f;
		int32_t air = 0;
		int32_t buffered = 0;
		bool standing = false;
		bool started = false;

	};

	struct [[lathe::component]] coin {

		int32_t worth = 1;

	};

	struct [[lathe::component]] follow {

		float ahead = 1.5f;
		float rate = 5.0f;
		float low = -100.0f;
		float left = -1000000.0f;
		float right = 1000000.0f;

	};

	struct [[lathe::resource]] tally {

		int32_t tick = 0;
		int32_t taken = 0;
		int32_t left = 0;
		int32_t done_tick = -1;
		bool done = false;

	};

}