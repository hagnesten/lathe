#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/spectrum/fourier/fourier.h"

#define ONSETS_BANDS 24
#define ONSETS_LOWEST 40.0
#define ONSETS_HIGHEST 16000.0
#define ONSETS_SIZE_SECONDS 0.04
#define ONSETS_SHARE 4
#define ONSETS_PAST 43
#define ONSETS_STRENGTH 1000.0f
#define ONSETS_FLOOR 0.1f
#define ONSETS_OVER 1.6f
#define ONSETS_APART_SECONDS 0.06

namespace sound {

	struct onsets {

		fourier plan;
		stock::list < float > window;
		stock::list < float > held;
		stock::list < float > block;
		stock::list < float > real;
		stock::list < float > imaginary;
		int32_t edges [ ONSETS_BANDS + 1 ] = { };
		int32_t sample_rate = 0;
		int32_t step = 0;
		int32_t filled = 0;
		int64_t frame = 0;
		float window_power = 1.0f;
		float bands [ ONSETS_BANDS ] = { };
		float before [ ONSETS_BANDS ] = { };
		float past [ ONSETS_PAST ] = { };
		int32_t next = 0;
		float rise = 0.0f;
		bool above = false;
		int64_t struck = -1;
		int32_t strikes = 0;

	};

	bool onsets_start ( onsets& ear, int32_t sample_rate );

	void onsets_take ( onsets& ear, const float* samples, int32_t frames );

	void onsets_measure ( onsets& ear );

	void onsets_weigh ( onsets& ear );

}