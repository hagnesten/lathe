#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/effects/line/line.h"

#define CHORUS_DELAY_MOST 0.05
#define CHORUS_DEPTH_MOST 0.02
#define CHORUS_NEAREST 3.0
#define CHORUS_FEEDBACK_MOST 0.95

namespace sound {

	struct chorus {

		delay_line line;
		int32_t sample_rate = 0;
		double turn = 0.0;
		double turn_step = 0.0;
		double middle = 0.0;
		double middle_before = 0.0;
		double swing = 0.0;
		double swing_before = 0.0;
		float feedback = 0.0f;
		float wet = 0.0f;
		float wet_before = 0.0f;
		bool fresh = true;

		bool make ( int32_t channel_count, int32_t rate );

		void reset ( );

		void shape ( double hertz, double depth_seconds, double delay_seconds, double feedback_share, double mix );

		void process ( float* const* planes, int32_t frames );

	};

}