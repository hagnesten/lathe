#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/threading/atomic/atomic.h"
#include "sdk/lathe/lathe.h"
#include "sound/mixing/mixer/mixer.h"
#include "sound/sources/clip/clip.h"

#define LATENCY_SECOND 1000000000ll
#define LATENCY_SETTLE 0.25
#define LATENCY_JUMP 0.2
#define LATENCY_BEND 0.5
#define LATENCY_TAPS_MOST 64
#define LATENCY_AHEAD 0.5
#define LATENCY_PACE_LEAST 20.0f
#define LATENCY_PACE_MOST 240.0f
#define LATENCY_LATE_MOST 1.0f
#define LATENCY_CLICK_RATE 48000
#define LATENCY_CLICK_FRAMES 960
#define LATENCY_CLICK_TONE 1200.0f
#define LATENCY_CLICK_FALL 0.004f

namespace play {

	struct latency_test {

		bool on = false;
		bool silent = false;
		double period = 0.0;
		int64_t first = 0;
		double begins = 0.0;
		int64_t made = 0;
		stock::list < double > taps;

	};

	struct latency_state {

		stock::atomic < int64_t > origin;
		double heard = 0.0;
		double spent = 0.0;
		double system = 0.0;
		int64_t looked = 0;
		float sound = 0.0f;
		float input = 0.0f;
		latency_test test;
		sound::clip click;

	};

	void latency_filled ( latency_state& state, int64_t now, int64_t frame, int32_t sample_rate );

	double latency_reach ( const latency_state& state, int64_t now, double mixed );

	void latency_follow ( latency_state& state, int64_t now, double reach );

	int64_t latency_spend ( latency_state& state );

	bool latency_begin ( latency_state& state, const sound::mixer& mixer, bool silent, float pace );

	void latency_clicks ( latency_state& state, sound::mixer& mixer );

	bool latency_tap ( latency_state& state, double seconds_ago );

	bool latency_set ( latency_state& state, float sound, float input );

	double latency_middle ( stock::list < double > values );

	lathe::latency_facts latency_look ( const latency_state& state );

	int64_t latency_frame ( const latency_state& state, int32_t sample_rate );

	void latency_stop ( latency_state& state );

}