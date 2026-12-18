#pragma once

#include "lathe.h"

#define EMBER_WIDTH 1280.0f
#define EMBER_HEIGHT 720.0f
#define EMBER_RATE 60
#define EMBER_SPARKS_MOST 6
#define EMBER_DRIFTERS_MOST 32
#define EMBER_MOTES_MOST 512
#define EMBER_HEAT_MOST 100.0f
#define EMBER_PLAYER_RADIUS 14.0f
#define EMBER_SPARK_RADIUS 8.0f
#define EMBER_PUSH 3200.0f
#define EMBER_KEEP 0.89f
#define EMBER_DASH_SPEED 980.0f
#define EMBER_DASH_KEEP 0.95f
#define EMBER_DASH_COST 4.0f
#define EMBER_SPARK_HEAT 12.0f
#define EMBER_HIT_HEAT 20.0f
#define EMBER_SPARKS_PER_LEVEL 8
#define EMBER_COMBO_MOST 5
#define EMBER_COMBO_TICKS 96
#define EMBER_DASH_TICKS 12
#define EMBER_DASH_WAIT 54
#define EMBER_GUARD_TICKS 90
#define EMBER_WAKE_TICKS 60
#define EMBER_OVER_WAIT 90
#define EMBER_STREAM 0x454D424552ull
#define EMBER_BUTTON_DASH 0x01u
#define EMBER_BUTTON_START 0x02u
#define EMBER_SPARK 0x01u
#define EMBER_HIT 0x02u
#define EMBER_DASH 0x04u
#define EMBER_LEVEL 0x08u
#define EMBER_OVER 0x10u
#define EMBER_TONE_SPARK 0
#define EMBER_TONE_HEAT 1
#define EMBER_TONE_COLD 2
#define EMBER_TONE_TRAIL 3

namespace ember {

	struct [[lathe::component]] body {

		float x = 0.0f;
		float y = 0.0f;
		float vx = 0.0f;
		float vy = 0.0f;
		float last_x = 0.0f;
		float last_y = 0.0f;

	};

	struct [[lathe::tag]] player {

	};

	struct [[lathe::component]] spark {

		int32_t age = 0;

	};

	struct [[lathe::component]] drifter {

		float radius = 0.0f;
		int32_t age = 0;

	};

	struct [[lathe::component]] mote {

		int32_t life = 0;
		int32_t span = 0;
		int32_t tone = 0;

	};

	struct [[lathe::resource]] arena_state {

		uint64_t seed = 1;
		uint64_t random = 0;
		uint64_t stream = 1;
		float heat = EMBER_HEAT_MOST;
		int32_t tick = 0;
		int32_t score = 0;
		int32_t taken = 0;
		int32_t level = 1;
		int32_t combo = 0;
		int32_t combo_left = 0;
		int32_t dash_left = 0;
		int32_t dash_wait = 0;
		int32_t guard = 0;
		int32_t over_tick = -1;
		int32_t motes = 0;
		int32_t best = 0;
		bool over = false;
		bool started = false;

	};

	struct [[lathe::resource ( frame )]] pilot_state {

		bool on = false;
		int32_t wait = 0;

	};

	struct [[lathe::event]] happened {

		uint32_t what = 0;
		int32_t combo = 0;
		float x = 0.0f;

	};

}