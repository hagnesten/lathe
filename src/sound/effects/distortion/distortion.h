#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/effects/biquad/biquad.h"

#define DISTORTION_CHUNK 64
#define DISTORTION_TONE_Q 0.7071067811865476

namespace sound {

	struct distortion {

		biquad tone;
		double last [ BIQUAD_CHANNELS_MOST ] = { };
		double drive = 1.0;
		double drive_before = 1.0;
		float level = 1.0f;
		float level_before = 1.0f;
		float wet = 1.0f;
		float wet_before = 1.0f;
		bool fresh = true;

		void shape ( double drive_decibels, double tone_hertz, double level_decibels, double mix, int32_t sample_rate );

		void reset ( );

		void process ( float* const* planes, int32_t channels, int32_t frames );

	};

}